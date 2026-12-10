static esp_err_t statusHandler(httpd_req_t *req) {
    String body="BTTL_BOT_OK\n";
    body+="camera="+String(cameraReady?"ready":"not_ready")+"\n";
    body+="sensor=OV7670\nresolution=320x240\npixel_format=GRAYSCALE\n";
    body+="stream_active="+String(isStreamActive()?"yes":"no")+"\n";
    body+="capture_fps="+String(captureFpsX100/100.0,2)+"\n";
    body+="transmit_fps="+String(transmitFpsX100/100.0,2)+"\n";
    body+="frames_sent="+String(framesSent)+"\n";
    body+="capture_failures="+String(captureFailures)+"\n";
    body+="invalid_frames="+String(invalidFrames)+"\n";
    body+="average_capture_ms="+String(averageCaptureUs/1000.0,2)+"\n";
    body+="average_transmit_ms="+String(averageTransmitUs/1000.0,2)+"\n";
    body+="xclk_hz="+String(CAMERA_XCLK_HZ)+"\n";
    body+="psram="+String(psramFound()?"yes":"no")+"\n";
    body+="mcp23017="+String(mcpReady?"ready":"not_ready")+"\n";
    body+="pwm="+String(pwmReady?"ready":"not_ready")+"\n";
    body+="armed="+String(systemArmed?1:0)+"\n";
    body+="uptime_ms="+String(millis())+"\n";
    body+="reset_reason="+String((int)esp_reset_reason())+"\n";
    body+="safety_trips="+String(safetyTripCount)+"\n";
    body+="mcp_io_failures="+String(mcpIoFailures)+"\n";
    body+="controller_client="+String(controllerClient==NO_WS_CLIENT?-1:(int)controllerClient)+"\n";
    body+="battery_pin_mv="+String(batteryPinMv)+"\n";
    body+="battery_mv="+String(batteryMv)+"\n";
    body+="resting_battery_mv="+String(restingBatteryMv)+"\n";
    body+="motor_pwm_limit_percent="+String(motorDutyLimitPercent)+"\n";
    body+="hammer_battery_allowed="+String(hammerBatteryAllowed(millis())?"yes":"no")+"\n";
    body+="wifi_clients="+String(WiFi.softAPgetStationNum())+"\n";
    static const char *tofNames[4] = {"front", "left", "right", "rear"};
    for (int i = 0; i < 4; ++i) {
        body += "tof_" + String(tofNames[i]) + "_initialized=" +
                String(tofReady[i] ? "yes" : "no") + "\n";
        body += "tof_" + String(tofNames[i]) + "_mm=" + String(tofMm[i]) + "\n";
        body += "tof_" + String(tofNames[i]) + "_updates=" + String(tofUpdateCount[i]) + "\n";
    }
    body += "hammer_l_phase=" + String((int)hammerL.phase) + "\n";
    body += "hammer_r_phase=" + String((int)hammerR.phase) + "\n";
    body += "hammer_l_switches=" + String(hammerSwitchValid ? (int)hammerSwitchL : -1) + "\n";
    body += "hammer_r_switches=" + String(hammerSwitchValid ? (int)hammerSwitchR : -1) + "\n";
    body += "impact_adc=" + String(lastImpactAdc) + "\n";
    body += "impact_peak_adc=" + String(impactPeakAdc) + "\n";
    body += "impact_threshold_adc=" + String(IMPACT_THRESHOLD_ADC) + "\n";
    body += "impact_baseline_adc=" + String(impactBaselineAdc) + "\n";
    body += "impact_peak_excursion=" + String(impactPeakExcursion) + "\n";
    body += "impact_recent_excursion=" + String(impactRecentExcursion()) + "\n";
    body += "hits_detected=" + String(hitCount) + "\n";
    body += "dual_smash_hits=" + String(dualHitCount) + "\n";
    body += "speaker_pwm_ready=" + String(audioReady ? "yes" : "no") + "\n";
    httpd_resp_set_type(req,"text/plain");
    httpd_resp_set_hdr(req,"Access-Control-Allow-Origin","*");
    httpd_resp_set_hdr(req,"Cache-Control","no-store");
    return httpd_resp_send(req,body.c_str(),body.length());
}

static const char ROOT_HTML[] PROGMEM=R"HTML(
<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BTTL camera</title>
<style>body{background:#171717;color:white;font:14px sans-serif;text-align:center}
canvas{width:min(96vw,960px);image-rendering:pixelated}</style>
<h1>BTTL camera</h1><canvas id="camera" width="320" height="240"></canvas>
<p id="state">Connecting</p><pre id="info"></pre>
<script>
const canvas=document.getElementById('camera'),ctx=canvas.getContext('2d');
const state=document.getElementById('state'),info=document.getElementById('info');
let last=null,frames=0,fpsStart=performance.now();
async function status(){try{info.textContent=await(await fetch('/status',{cache:'no-store'})).text()}catch{}}
async function stream(){for(;;){let reader;try{
 const response=await fetch('/raw',{cache:'no-store'});
 if(!response.ok||!response.body)throw Error('HTTP '+response.status);
 reader=response.body.getReader();let pending=new Uint8Array(0);
 for(;;){const {value,done}=await reader.read();if(done)throw Error('Stream ended');
 const next=new Uint8Array(pending.length+value.length);next.set(pending);next.set(value,pending.length);pending=next;
 while(pending.length>=16){
  if(pending[0]!==66||pending[1]!==84||pending[2]!==84||pending[3]!==76){pending=pending.subarray(1);continue}
  const d=new DataView(pending.buffer,pending.byteOffset,16);
  const seq=d.getUint32(4,true),w=d.getUint16(8,true),h=d.getUint16(10,true),len=d.getUint32(12,true);
  if(w!==320||h!==240||len!==76800){pending=pending.subarray(1);continue}
  if(pending.length<16+len)break;
  if(last!==null&&((seq-last)>>>0)!==1)state.textContent='Frame sequence gap';
  last=seq;const image=ctx.createImageData(w,h);
  for(let i=0;i<len;i++){const v=pending[16+i],j=i*4;image.data[j]=image.data[j+1]=image.data[j+2]=v;image.data[j+3]=255}
  ctx.putImageData(image,0,0);pending=pending.subarray(16+len);frames++;
  const elapsed=performance.now()-fpsStart;
  if(elapsed>=1000){state.textContent='LIVE / '+(frames*1000/elapsed).toFixed(1)+' FPS';frames=0;fpsStart=performance.now()}
 }
 if(pending.length>153632)throw Error('Invalid frame data');
 }}catch(e){state.textContent='Reconnecting: '+e.message}
 finally{if(reader)await reader.cancel().catch(()=>{})}
 await new Promise(r=>setTimeout(r,1000))
}}
status();setInterval(status,3000);stream();
</script></html>
)HTML";
static esp_err_t rootHandler(httpd_req_t *req) {
    httpd_resp_set_type(req,"text/html");
    httpd_resp_set_hdr(req,"Cache-Control","no-store");
    return httpd_resp_send(req,ROOT_HTML,HTTPD_RESP_USE_STRLEN);
}
static esp_err_t streamHandler(httpd_req_t *req) { return rootHandler(req); }

static void startHttpServer() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    config.server_port = 80;
    config.ctrl_port = 32768;

    config.task_priority = 2;
    config.stack_size = 8192;

    config.max_open_sockets = 5;
    config.lru_purge_enable = true;
    config.send_wait_timeout = 5;

    esp_err_t err = httpd_start(
        &cameraHttpd,
        &config
    );

    if (err != ESP_OK) {
        serialLine("ERROR: HTTP server failed");
        return;
    }

    httpd_uri_t rootUri = {};

    rootUri.uri = "/";
    rootUri.method = HTTP_GET;
    rootUri.handler = rootHandler;

    httpd_register_uri_handler(
        cameraHttpd,
        &rootUri
    );

    httpd_uri_t streamUri = {};

    streamUri.uri = "/stream";
    streamUri.method = HTTP_GET;
    streamUri.handler = streamHandler;

    httpd_register_uri_handler(
        cameraHttpd,
        &streamUri
    );

    httpd_uri_t rawUri = {};
    rawUri.uri="/raw"; rawUri.method=HTTP_GET; rawUri.handler=rawHandler;
    httpd_register_uri_handler(cameraHttpd,&rawUri);

    httpd_uri_t statusUri = {};

    statusUri.uri = "/status";
    statusUri.method = HTTP_GET;
    statusUri.handler = statusHandler;

    httpd_register_uri_handler(
        cameraHttpd,
        &statusUri
    );

    serialLine("HTTP server started on port 80");
    serialLine("Camera viewer: http://192.168.4.1/stream");
    serialLine("Raw video: http://192.168.4.1/raw");
    serialLine("Status: http://192.168.4.1/status");
}
