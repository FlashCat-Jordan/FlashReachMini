// SPDX-License-Identifier: CC-BY-NC-SA-4.0
// bake_keyframes.cc —— 把网页控制台「动作录制」面板导出的关键帧 JSON 烘焙成固件表。
//
// 输入：keyframes_bake/_manifest.txt（每行一个动作名）+ keyframes_bake/<name>.json
//   JSON 形如（由网页 recExport 生成）：
//   {"name":"my_wave","sample_ms":25,"frames":[{"s":{"s1":90,"s2":90,"s3":90,"s4":90,"s5":90,"s6":90},"dur_ms":300},{"s":{"s1":100,...},"dur_ms":500}]}
//   语义：dur_ms = 从上一帧过渡到本帧的时间（毫秒）；首帧从中立 90 过渡。
//
// 重采样：按 sample_ms（默认 25）线性插值，每帧过渡段切成 round(dur_ms/sample_ms) 步，
//   末步恰好落在该帧位姿上，保证连续。
//
// 输出：../../main/boards/otto-robot/reachy_user_moves_data.h（inline const 防止每 TU 复制撑爆 flash）
//
// 编译运行（须在 tools/reachy_bake/ 目录下，因输出用相对路径）：
//   clang++ -std=c++17 -O2 bake_keyframes.cc -o bake_keyframes && ./bake_keyframes

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>

namespace {

// ---------------- 极小 JSON 解析器（子集：obj/arr/str/num） ----------------
struct Json {
    enum Type { NUL, NUM, STR, ARR, OBJ };
    Type type = NUL;
    double num = 0;
    std::string str;
    std::vector<Json> arr;
    std::vector<std::pair<std::string, Json>> obj;
    const Json* find(const std::string& key) const {
        for (auto& p : obj) if (p.first == key) return &p.second;
        return nullptr;
    }
    int as_int(const std::string& key, int def) const {
        const Json* j = find(key);
        return (j && j->type == NUM) ? (int)j->num : def;
    }
};

struct Parser {
    const char* s;
    size_t i = 0;
    explicit Parser(const char* str) : s(str) {}
    void ws() { while (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r') i++; }
    Json parse() { ws(); return val(); }
    Json val() {
        ws();
        char c = s[i];
        if (c == '"') return str();
        if (c == '{') return obj();
        if (c == '[') return arr();
        return num();  // 数字（true/false/null 不会出现）
    }
    Json str() {
        Json j; j.type = Json::STR; i++;  // 跳过 "
        std::string out;
        while (s[i] && s[i] != '"') {
            if (s[i] == '\\') {
                i++;
                char e = s[i];
                switch (e) {
                    case 'n': out += '\n'; break;
                    case 't': out += '\t'; break;
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    default: out += e; break;
                }
                i++;
            } else {
                out += s[i++];
            }
        }
        i++;  // 跳过结尾 "
        j.str = out;
        return j;
    }
    Json num() {
        Json j; j.type = Json::NUM;
        size_t start = i;
        if (s[i] == '-') i++;
        while (s[i] && (s[i] == '.' || s[i] == 'e' || s[i] == 'E' || s[i] == '+' || s[i] == '-' ||
                        (s[i] >= '0' && s[i] <= '9')))
            i++;
        j.num = atof(s + start);
        return j;
    }
    Json arr() {
        Json j; j.type = Json::ARR; i++;  // 跳过 [
        ws();
        if (s[i] == ']') { i++; return j; }
        while (true) {
            j.arr.push_back(val());
            ws();
            if (s[i] == ',') { i++; continue; }
            if (s[i] == ']') { i++; break; }
            break;
        }
        return j;
    }
    Json obj() {
        Json j; j.type = Json::OBJ; i++;  // 跳过 {
        ws();
        if (s[i] == '}') { i++; return j; }
        while (true) {
            ws();
            Json k = str();  // key 必为字符串
            ws();
            if (s[i] == ':') i++;
            Json v = val();
            j.obj.emplace_back(k.str, std::move(v));
            ws();
            if (s[i] == ',') { i++; continue; }
            if (s[i] == '}') { i++; break; }
            break;
        }
        return j;
    }
};

Json parse_file(const char* path, bool& ok) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { ok = false; return Json{}; }
    std::stringstream ss; ss << f.rdbuf();
    std::string content = ss.str();  // 必须有具名变量，c_str() 指针的生命周期才覆盖解析过程
    Parser p(content.c_str());
    Json r = p.parse();
    ok = true;
    return r;
}

// 名字转合法 C 标识符
std::string sanitize(const std::string& n) {
    std::string r;
    for (char c : n) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')
            r += c;
        else
            r += '_';
    }
    if (r.empty() || (r[0] >= '0' && r[0] <= '9')) r = "m_" + r;
    return r;
}

}  // namespace

int main() {
    const char* manifest_path = "keyframes_bake/_manifest.txt";
    const char* out_path = "../../main/boards/otto-robot/reachy_user_moves_data.h";
    const int kDefaultSampleMs = 25;

    std::ifstream mf(manifest_path);
    if (!mf) {
        fprintf(stderr, "无法打开 manifest: %s（请先创建，每行一个动作名）\n", manifest_path);
        return 1;
    }

    std::vector<std::string> names;
    std::string line;
    while (std::getline(mf, line)) {
        size_t a = line.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) continue;
        size_t b = line.find_last_not_of(" \t\r\n");
        std::string n = line.substr(a, b - a + 1);
        if (!n.empty() && n[0] != '#') names.push_back(n);
    }
    fprintf(stderr, "manifest 读取 %zu 个动作\n", names.size());

    FILE* out = fopen(out_path, "w");
    if (!out) {
        fprintf(stderr, "无法写输出: %s\n", out_path);
        return 1;
    }

    fprintf(out, "// SPDX-License-Identifier: CC-BY-NC-SA-4.0\n");
    fprintf(out, "// 自动生成文件 —— 由 tools/reachy_bake/bake_keyframes.cc 生成，勿手改。\n");
    fprintf(out, "// 用户用网页控制台「动作录制」面板录制的关键帧，经 baker 重采样后烘焙于此。\n");
    fprintf(out, "// samples 为 [num_samples][6] 的绝对 0-180 度整数值（90=水平），播放时直接下发，\n");
    fprintf(out, "// 不经过 center_deg_/gain（与 servo_sequences / MoveServos 的绝对度语义一致）。\n\n");
    fprintf(out, "#pragma once\n#include <cstdint>\n\nnamespace reachy {\n\n");
    fprintf(out, "constexpr int kUserSampleMs = %d;\n\n", kDefaultSampleMs);
    fprintf(out, "struct BakedUserMove {\n    const char* name;\n    int num_samples;\n    const int16_t* samples;  // [num_samples][6], 绝对 0-180 度\n};\n\n");

    struct Entry { std::string name; std::string id; int num_samples; };
    std::vector<Entry> entries;

    for (const auto& name : names) {
        std::string path = "keyframes_bake/" + name + ".json";
        bool ok = false;
        Json root = parse_file(path.c_str(), ok);
        if (!ok || root.type != Json::OBJ) {
            fprintf(stderr, "[跳过] %s: 解析失败\n", path.c_str());
            continue;
        }
        int sample_ms = root.as_int("sample_ms", kDefaultSampleMs);
        if (sample_ms < 5) sample_ms = 5;
        const Json* frames = root.find("frames");
        if (!frames || frames->type != Json::ARR || frames->arr.empty()) {
            fprintf(stderr, "[跳过] %s: 无 frames\n", path.c_str());
            continue;
        }

        struct Frame { int d[6]; int dur_ms; };
        std::vector<Frame> frs;
        for (const auto& fr : frames->arr) {
            const Json* s = fr.find("s");
            if (!s) continue;
            Frame f;
            for (int k = 0; k < 6; k++) {
                char key[4]; snprintf(key, sizeof(key), "s%d", k + 1);
                f.d[k] = s->as_int(key, 90);
                if (f.d[k] < 0) f.d[k] = 0;
                if (f.d[k] > 180) f.d[k] = 180;
            }
            f.dur_ms = fr.as_int("dur_ms", 300);
            if (f.dur_ms < 5) f.dur_ms = 5;
            frs.push_back(f);
        }
        if (frs.empty()) {
            fprintf(stderr, "[跳过] %s: frames 为空\n", path.c_str());
            continue;
        }

        // 重采样：从中立 90 逐段线性插值，末步恰好落在帧位姿上
        std::vector<int16_t> samples;
        int prev[6] = {90, 90, 90, 90, 90, 90};
        for (const auto& fr : frs) {
            int nsteps = (int)lround((double)fr.dur_ms / sample_ms);
            if (nsteps < 1) nsteps = 1;
            for (int k = 1; k <= nsteps; k++) {
                double frac = (double)k / nsteps;
                for (int j = 0; j < 6; j++) {
                    double v = prev[j] + (fr.d[j] - prev[j]) * frac;
                    int iv = (int)lround(v);
                    if (iv < 0) iv = 0;
                    if (iv > 180) iv = 180;
                    samples.push_back((int16_t)iv);
                }
            }
            for (int j = 0; j < 6; j++) prev[j] = fr.d[j];
        }

        int num_samples = (int)samples.size() / 6;
        std::string id = sanitize(name);
        fprintf(out, "static const int16_t kUser_%s[] = {", id.c_str());
        for (size_t i = 0; i < samples.size(); i++) {
            if (i % 6 == 0) fprintf(out, "\n    ");
            fprintf(out, "%3d,", samples[i]);
        }
        fprintf(out, "\n};  // %s: %d 采样 @%dms (%.1fs)\n\n",
                name.c_str(), num_samples, sample_ms, num_samples * sample_ms / 1000.0);
        entries.push_back({name, id, num_samples});
        fprintf(stderr, "[烘焙] %s -> kUser_%s, %d 采样\n", name.c_str(), id.c_str(), num_samples);
    }

    fprintf(out, "inline const BakedUserMove kBakedUserMoves[] = {\n");
    for (const auto& e : entries) {
        fprintf(out, "    {\"%s\", %d, kUser_%s},\n", e.name.c_str(), e.num_samples, e.id.c_str());
    }
    fprintf(out, "};\n");
    fprintf(out, "constexpr int kBakedUserMoveCount = %zu;\n\n", entries.size());
    fprintf(out, "}  // namespace reachy\n");

    fclose(out);
    fprintf(stderr, "写入 %s (%zu 个动作)\n", out_path, entries.size());
    return 0;
}
