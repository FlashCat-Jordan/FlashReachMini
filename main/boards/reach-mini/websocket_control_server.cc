#include "websocket_control_server.h"
#include "mcp_server.h"
#include <esp_log.h>
#include <esp_http_server.h>
#include <sys/param.h>
#include <cstring>
#include <cstdlib>
#include <map>

static const char* TAG = "WSControl";

WebSocketControlServer* WebSocketControlServer::instance_ = nullptr;

// ---- 控制网页（自包含，离线可用；AP/STA 下浏览器打开 http://<ip>:8080/ 即可）----
static const char* kControlHtml = R"HTML(<!DOCTYPE html>
<html lang="zh"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Reachy 控制台</title><style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;font-family:system-ui,-apple-system,sans-serif;background:#0b0f14;color:#e6edf3;padding:10px;max-width:680px;margin:0 auto}
h2{font-size:16px;margin:14px 0 8px;color:#7dd3fc;border-bottom:1px solid #1f2a37;padding-bottom:4px}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
button{background:#1f2a37;color:#e6edf3;border:1px solid #334155;border-radius:8px;padding:10px 12px;font-size:14px;cursor:pointer;flex:1;min-width:70px}
button:active{transform:scale(.97)}
.btn-go{background:#1d4ed8;border-color:#1e40af}
.btn-stop{background:#b91c1c;border-color:#991b1b;font-weight:bold;font-size:16px}
.btn-zero{background:#7c2d12;border-color:#9a3412}
.btn-home{background:#15803d;border-color:#166534}
.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-top:8px}
.grid button{font-size:12px;padding:8px 4px;min-width:0}
input,select{background:#0f172a;color:#e6edf3;border:1px solid #334155;border-radius:6px;padding:8px;font-size:14px}
input[type=range]{padding:0;width:100%}
.lbl{font-size:12px;color:#94a3b8;margin:6px 0 2px}
.sl{display:flex;align-items:center;gap:8px}
.sl span{width:30px;font-size:12px}
.sl input{flex:1}
.sl b{width:34px;text-align:right;font-variant-numeric:tabular-nums}
.pill{padding:3px 8px;border-radius:99px;font-size:12px;background:#334155}
#conn.off{background:#7f1d1d}#conn.on{background:#15803d}
#log{width:100%;height:90px;background:#0f172a;color:#94a3b8;border:1px solid #1f2a37;border-radius:6px;padding:6px;font-size:11px;font-family:monospace;resize:vertical}
</style></head><body>
<div class="row" style="justify-content:space-between"><h2 style="border:none;margin:0">Reachy 控制台</h2><span id="conn" class="pill off">未连接</span></div>
<button class="btn-stop" onclick="call('self.reachmini.stop',{})">⏹ 停止 / 复位</button>
<div class="row" style="margin-top:6px"><button class="btn-home" onclick="call('self.reachmini.action',{action:'home'})">⌂ 回零位</button>
<button class="btn-zero" onclick="if(confirm('把当前6舵机读数固化为头部零位并保存？请先手动把头调水平！'))call('self.reachmini.set_zero',{})">⊕ 标定零位</button></div>

<h2>💃 预设舞蹈</h2>
<div class="row">
<select id="move" style="flex:2"></select>
<span class="lbl">次数<input id="cyc" type="number" value="2" min="1" max="10" style="width:54px"></span>
<span class="lbl">BPM<input id="bpm" type="number" value="114" min="60" max="180" style="width:64px"></span>
</div>
<button class="btn-go" onclick="dance()">▶ 跳舞</button>
<div class="grid" id="qg"></div>

<h2>🎮 舵机直控（s1..s6，0-180，90=水平）</h2>
<div id="sliders"></div>
<div class="row" style="margin-top:8px"><span class="lbl">速度ms<input id="spd" type="number" value="600" min="100" max="3000" style="width:80px"></span>
<button class="btn-go" onclick="servos()">⤵ 下发位置</button>
<button onclick="home90()">归 90</button></div>

<h2>🔧 微调</h2>
<div id="trims"></div>
<div class="row"><button onclick="call('self.reachmini.get_trims',{})">读取微调</button><button class="btn-go" onclick="setTrim()">保存微调</button></div>

<h2>🎬 动作录制</h2>
<div class="row"><span class="lbl">本帧过渡ms<input id="recDur" type="number" value="500" min="50" max="3000" style="width:80px"></span>
<span class="lbl">已录 <b id="recCnt">0</b> 帧</span></div>
<div class="row">
<button class="btn-go" onclick="recFrame()">🔘 记录这一帧</button>
<button class="btn-home" onclick="recPreview()">▶ 预览播放</button>
<button onclick="recClear()">✖ 清空</button>
<button onclick="recExport()">📋 导出JSON</button></div>
<textarea id="recOut" readonly style="width:100%;height:70px;background:#0f172a;color:#94a3b8;border:1px solid #334155;border-radius:6px;padding:6px;font-size:11px;font-family:monospace;resize:vertical"></textarea>

<h2>📋 日志</h2>
<textarea id="log" readonly></textarea>

<script>
const MOVES=[
// 原 20 个
['simple_nod','点头'],['head_tilt_roll','侧歪头'],['side_to_side_sway','左右摇摆'],['dizzy_spin','晕眩转圈'],['stumble_and_recover','踉跄恢复'],['headbanger_combo','甩头'],['interwoven_spirals','交织螺旋'],['sharp_side_tilt','快速侧倾'],['side_peekaboo','躲猫猫'],['yeah_nod','点头yeah'],['uh_huh_tilt','嗯哼倾斜'],['neck_recoil','缩脖子'],['chin_lead','下巴前引'],['groovy_sway_and_roll','摇摆侧倾'],['chicken_peck','啄米'],['side_glance_flick','侧瞥'],['polyrhythm_combo','多节奏'],['grid_snap','网格定位'],['pendulum_swing','钟摆'],['jackson_square','方形轨迹'],
// 点头/低头
['slow_lower_head','慢慢低下头'],['gentle_nod','轻轻点头'],['double_nod','两下点头'],['deep_bow','深鞠躬'],['yes_yes','连连点头'],['sleepy_nod','困倦点头'],['shy_nod','害羞点头'],['ponder_nod','沉思点头'],['respect_bow','致敬鞠躬'],['tuck_chin','收下巴'],['nod_and_tilt','点头加侧歪'],['eager_nod','急切点头'],
// 左右看/摇头
['look_left_right','左右看'],['quick_glance','快速瞥'],['double_take','回头看'],['curious_scan','好奇扫视'],['watchful','警觉张望'],['shy_glance','害羞一瞥'],['suspicious_look','狐疑打量'],['nod_no_no','摇头说不'],['peek_left','偷看左'],['peek_right','偷看右'],['scanning_horizon','扫视地平线'],['alert_turn','警觉转头'],['owl_sweep','猫头鹰扫视'],
// 害羞/躲闪
['shy_hide','害羞躲'],['coy_tuck','怯生生'],['bashful','腼腆'],['shy_peek_back','害羞偷看'],['flinch','退缩'],['shy_bounce','害羞蹦跶'],['embarrassed','尴尬'],['timid_nod','胆怯点头'],
// 藏起来
['hide_down','缩下去'],['duck_down','猛低头'],['sink_and_peek','缩下去偷看'],['turtle_tuck','缩脖子'],['crouch_hide','蹲下藏'],['peekaboo_hide','躲猫猫藏'],['shrink_back','缩回'],
// 转圈/螺旋
['slow_spin','慢转圈'],['spiral_roll_pitch','螺旋侧倾'],['vortex','漩涡'],['corkscrew','开塞钻'],['wobble_spin','摇晃转'],['helicopter','直升机'],['orbit','轨道'],['spin_and_recover','转完恢复'],['twirl','旋转'],
// 跳舞
['happy_dance','开心跳'],['groove_bounce','律动蹦'],['hip_sway','扭胯'],['bouncy_castle','蹦床'],['freestyle','自由式'],['robot_dance','机器舞'],['disco_point','迪斯科指'],['funk_step','放克步'],['shimmy','摆腰'],['boogie','布吉'],['twerk_bounce','抖蹦'],['salsa','萨尔萨'],['headbang_fast','快甩头'],['pop_and_lock','机械锁舞'],['wave_dance','波浪舞'],['mamba','曼巴'],
// 弹跳
['gentle_bounce','轻弹'],['bounce_and_nod','蹦着点头'],['spring_up','弹起'],['pogo','蹦蹦跳'],['float_bob','漂浮'],['heartbeat','心跳'],['breathe','呼吸'],
// 侧歪
['head_tilt_slow','慢歪头'],['wobble_head','摇晃头'],['drunken_sway','醉摇'],['off_balance','失衡'],['lean_left','左倾'],['lean_right','右倾'],['floppy','松垮'],['swing_low','大幅慢摆'],['zigzag','折线摆'],
// 情绪
['surprised','惊讶'],['thinking','思考'],['laughing','大笑'],['sleepy','困倦'],['alert_gaze','警觉凝视'],['confused','困惑'],['happy_bounce','开心蹦'],['sad_droop','难过垂头'],['angry_shake','生气摇头'],['bored_sag','无聊下垂'],['curious_lean','好奇探身'],['scared_cower','害怕缩'],['excited_wiggle','兴奋扭动'],['proud_lift','骄傲昂首'],['shy_blush','害羞脸红'],['drowsy','昏昏欲睡'],['flirt_flip','撩发'],['sassy_swing','火辣摇摆'],['wave_hello','打招呼挥手']
];
let sel=document.getElementById('move');MOVES.forEach(m=>{let o=document.createElement('option');o.value=m[0];o.textContent=m[0]+' · '+m[1];sel.appendChild(o);});
let qg=document.getElementById('qg');MOVES.forEach(m=>{let b=document.createElement('button');b.textContent=m[1];b.title=m[0];b.onclick=()=>{sel.value=m[0];dance();};qg.appendChild(b);});
let sl=document.getElementById('sliders');for(let i=1;i<=6;i++){let d=document.createElement('div');d.className='sl';d.innerHTML='<span>s'+i+'</span><input type="range" min="0" max="180" value="90" id="sv'+i+'"><b id="sv'+i+'v">90</b>';sl.appendChild(d);let el=d.querySelector('input');el.oninput=()=>{document.getElementById('sv'+i+'v').textContent=el.value;};}
let tr=document.getElementById('trims');for(let i=1;i<=6;i++){let d=document.createElement('div');d.className='sl';d.innerHTML='<span>s'+i+'</span><input type="range" min="-50" max="50" value="0" id="tr'+i+'"><b id="tr'+i+'v">0</b>';tr.appendChild(d);let el=d.querySelector('input');el.oninput=()=>{document.getElementById('tr'+i+'v').textContent=el.value;};}
let ws=null,seq=1;
function log(s){let l=document.getElementById('log');l.value=(new Date().toLocaleTimeString()+' '+s+'\n')+l.value;}
function connect(){ws=new WebSocket('ws://'+location.host+'/ws');ws.onopen=()=>{document.getElementById('conn').textContent='已连接';document.getElementById('conn').className='pill on';log('WS 已连接');poll();};ws.onclose=()=>{document.getElementById('conn').textContent='未连接';document.getElementById('conn').className='pill off';log('WS 断开，3秒后重连');setTimeout(connect,3000);};ws.onerror=()=>{ws.close();};ws.onmessage=e=>{try{let r=JSON.parse(e.data);if(r&&r.result&&r.result.content){log('← '+r.result.content[0].text);}else log('← '+e.data);}catch(_){log('← '+e.data);}};}
function call(name,args){if(!ws||ws.readyState!=1){log('未连接，无法发送');return;}let m={jsonrpc:'2.0',id:seq++,method:'tools/call',params:{name:name,arguments:args}};ws.send(JSON.stringify(m));log('→ '+name+' '+JSON.stringify(args));}
function dance(){call('self.reachmini.dance',{move:document.getElementById('move').value,cycles:parseInt(document.getElementById('cyc').value),bpm:parseInt(document.getElementById('bpm').value)});}
function servos(){let s={};for(let i=1;i<=6;i++)s['s'+i]=parseInt(document.getElementById('sv'+i).value);call('self.reachmini.servo_sequences',{sequence:JSON.stringify({a:[{s:s,v:parseInt(document.getElementById('spd').value)}]})});}
function home90(){for(let i=1;i<=6;i++){document.getElementById('sv'+i).value=90;document.getElementById('sv'+i+'v').textContent='90';}servos();}
function setTrim(){let p=prompt('要保存哪个舵机的微调？输入 s1-s6','s1');if(!p)return;let v=parseInt(document.getElementById('tr'+p.slice(1)).value);call('self.reachmini.set_trim',{servo:p,trim_value:v});}
// ---- 动作录制（纯前端，复用 servo_sequences 摆位/预览）----
let recFrames=[];
function recUpdateCnt(){document.getElementById('recCnt').textContent=recFrames.length;}
function recFrame(){let s={};for(let i=1;i<=6;i++)s['s'+i]=parseInt(document.getElementById('sv'+i).value);recFrames.push({s:s,dur_ms:parseInt(document.getElementById('recDur').value)});recUpdateCnt();log('记录第'+recFrames.length+'帧: '+s.s1+','+s.s2+','+s.s3+','+s.s4+','+s.s5+','+s.s6+' ('+document.getElementById('recDur').value+'ms)');}
function recClear(){recFrames=[];recUpdateCnt();document.getElementById('recOut').value='';log('已清空录制');}
function recPreview(){if(recFrames.length===0){log('无帧可预览');return;}let a=recFrames.map(f=>({s:f.s,v:f.dur_ms}));call('self.reachmini.servo_sequences',{sequence:JSON.stringify({a:a})});log('预览播放 '+recFrames.length+' 帧...');}
function recExport(){if(recFrames.length===0){log('无帧可导出');return;}let name=prompt('给动作起个名字(英文/数字/下划线)','my_move');if(!name)return;let out={name:name,sample_ms:25,frames:recFrames};document.getElementById('recOut').value=JSON.stringify(out);log('已导出 '+recFrames.length+' 帧 → 下方文本框，复制内容交给我烘焙');}
function poll(){if(ws&&ws.readyState==1){call('self.reachmini.get_status',{});}setTimeout(poll,1800);}
connect();
</script></body></html>)HTML";

static esp_err_t index_handler(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    return httpd_resp_send(req, kControlHtml, HTTPD_RESP_USE_STRLEN);
}

WebSocketControlServer::WebSocketControlServer() : server_handle_(nullptr) {
    instance_ = this;
}

WebSocketControlServer::~WebSocketControlServer() {
    Stop();
    instance_ = nullptr;
}

esp_err_t WebSocketControlServer::ws_handler(httpd_req_t *req) {
    if (instance_ == nullptr) {
        return ESP_FAIL;
    }
    
    if (req->method == HTTP_GET) {
        ESP_LOGI(TAG, "Handshake done, the new connection was opened");
        instance_->AddClient(req);
        return ESP_OK;
    }
    
    httpd_ws_frame_t ws_pkt;
    uint8_t *buf = NULL;
    memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    
    /* Set max_len = 0 to get the frame len */
    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "httpd_ws_recv_frame failed to get frame len with %d", ret);
        return ret;
    }
    ESP_LOGI(TAG, "frame len is %d", ws_pkt.len);
    
    if (ws_pkt.len) {
        /* ws_pkt.len + 1 is for NULL termination as we are expecting a string */
        buf = (uint8_t*)calloc(1, ws_pkt.len + 1);
        if (buf == NULL) {
            ESP_LOGE(TAG, "Failed to calloc memory for buf");
            return ESP_ERR_NO_MEM;
        }
        ws_pkt.payload = buf;
        /* Set max_len = ws_pkt.len to get the frame payload */
        ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "httpd_ws_recv_frame failed with %d", ret);
            free(buf);
            return ret;
        }
        ESP_LOGI(TAG, "Got packet with message: %s", ws_pkt.payload);
    }
    
    ESP_LOGI(TAG, "Packet type: %d", ws_pkt.type);
    
    if (ws_pkt.type == HTTPD_WS_TYPE_CLOSE) {
        ESP_LOGI(TAG, "WebSocket close frame received");
        instance_->RemoveClient(req);
        free(buf);
        return ESP_OK;
    }
    
    if (ws_pkt.type == HTTPD_WS_TYPE_TEXT) {
        if (ws_pkt.len > 0 && buf != nullptr) {
            buf[ws_pkt.len] = '\0';
            instance_->HandleMessage(req, (const char*)buf, ws_pkt.len);
        }
    } else {
        ESP_LOGW(TAG, "Unsupported frame type: %d", ws_pkt.type);
    }
    
    free(buf);
    return ESP_OK;
}

bool WebSocketControlServer::Start(int port) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = port;
    config.max_open_sockets = 7;
    config.ctrl_port = 32769;

    httpd_uri_t ws_uri = {
        .uri = "/ws",
        .method = HTTP_GET,
        .handler = ws_handler,
        .user_ctx = nullptr,
        .is_websocket = true
    };

    if (httpd_start(&server_handle_, &config) == ESP_OK) {
        httpd_register_uri_handler(server_handle_, &ws_uri);

        // 控制网页：AP/STA 下浏览器打开 http://<ip>:8080/
        httpd_uri_t index_uri = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = index_handler,
            .user_ctx = nullptr,
            .is_websocket = false
        };
        httpd_register_uri_handler(server_handle_, &index_uri);

        ESP_LOGI(TAG, "WebSocket server started on port %d (control page at /)", port);
        return true;
    }

    ESP_LOGE(TAG, "Failed to start WebSocket server");
    return false;
}

void WebSocketControlServer::Stop() {
    if (server_handle_) {
        httpd_stop(server_handle_);
        server_handle_ = nullptr;
        clients_.clear();
        ESP_LOGI(TAG, "WebSocket server stopped");
    }
}

void WebSocketControlServer::HandleMessage(httpd_req_t *req, const char* data, size_t len) {
    if (data == nullptr || len == 0) {
        ESP_LOGE(TAG, "Invalid message: data is null or len is 0");
        return;
    }
    
    if (len > 4096) {
        ESP_LOGE(TAG, "Message too long: %zu bytes", len);
        return;
    }
    
    char* temp_buf = (char*)malloc(len + 1);
    if (temp_buf == nullptr) {
        ESP_LOGE(TAG, "Failed to allocate memory");
        return;
    }
    memcpy(temp_buf, data, len);
    temp_buf[len] = '\0';
    
    cJSON* root = cJSON_Parse(temp_buf);
    free(temp_buf);
    
    if (root == nullptr) {
        ESP_LOGE(TAG, "Failed to parse JSON");
        return;
    }

    // 支持两种格式：
    // 1. 完整格式：{"type":"mcp","payload":{...}}
    // 2. 简化格式：直接是MCP payload对象
    
    cJSON* payload = nullptr;
    cJSON* type = cJSON_GetObjectItem(root, "type");
    
    if (type && cJSON_IsString(type) && strcmp(type->valuestring, "mcp") == 0) {
        payload = cJSON_GetObjectItem(root, "payload");
        if (payload != nullptr) {
            cJSON_DetachItemViaPointer(root, payload);
            McpServer::GetInstance().ParseMessage(payload);
            cJSON_Delete(payload); 
        }
    } else {
        payload = cJSON_Duplicate(root, 1);
        if (payload != nullptr) {
            McpServer::GetInstance().ParseMessage(payload);
            cJSON_Delete(payload);
        }
    }
    
    if (payload == nullptr) {
        ESP_LOGE(TAG, "Invalid message format or failed to parse");
    }

    cJSON_Delete(root);
}

void WebSocketControlServer::AddClient(httpd_req_t *req) {
    int sock_fd = httpd_req_to_sockfd(req);
    if (clients_.find(sock_fd) == clients_.end()) {
        clients_[sock_fd] = req;
        ESP_LOGI(TAG, "Client connected: %d (total: %zu)", sock_fd, clients_.size());
    }
}

void WebSocketControlServer::RemoveClient(httpd_req_t *req) {
    int sock_fd = httpd_req_to_sockfd(req);
    clients_.erase(sock_fd);
    ESP_LOGI(TAG, "Client disconnected: %d (total: %zu)", sock_fd, clients_.size());
}

size_t WebSocketControlServer::GetClientCount() const {
    return clients_.size();
}

struct WsBroadcastJob {
    httpd_handle_t server;
    int fd;
    char* payload;
    size_t len;
};

static void ws_broadcast_send_job(void* arg) {
    WsBroadcastJob* job = static_cast<WsBroadcastJob*>(arg);

    httpd_ws_frame_t ws_pkt = {};
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    ws_pkt.payload = reinterpret_cast<uint8_t*>(job->payload);
    ws_pkt.len = job->len;
    ws_pkt.final = true;

    esp_err_t ret = httpd_ws_send_frame_async(job->server, job->fd, &ws_pkt);
    if (ret != ESP_OK) {
        ESP_LOGE("WSControl", "BroadcastMessage: send failed fd=%d err=%d", job->fd, ret);
    }

    free(job->payload);
    free(job);
}

void WebSocketControlServer::BroadcastMessage(const std::string& message) {
    if (!server_handle_ || clients_.empty()) {
        return;
    }

    for (auto& [fd, req] : clients_) {
        WsBroadcastJob* job = static_cast<WsBroadcastJob*>(malloc(sizeof(WsBroadcastJob)));
        if (!job) {
            ESP_LOGE(TAG, "BroadcastMessage: failed to allocate job");
            continue;
        }

        job->server = server_handle_;
        job->fd = fd;
        job->len = message.length();
        job->payload = static_cast<char*>(malloc(message.length() + 1));
        if (!job->payload) {
            ESP_LOGE(TAG, "BroadcastMessage: failed to allocate payload");
            free(job);
            continue;
        }
        memcpy(job->payload, message.c_str(), message.length());
        job->payload[message.length()] = '\0';

        esp_err_t ret = httpd_queue_work(server_handle_, ws_broadcast_send_job, job);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "BroadcastMessage: httpd_queue_work failed fd=%d err=%d", fd, ret);
            free(job->payload);
            free(job);
        }
    }
}
