#include "rtos_objects.h"
#include "webapi_task.h"
#include "button_task.h"
#include "led_task.h"
#include "heartbeat_task.h"
#include "adc_task.h"
#include "lwip/netif.h"
#include "lwip/dhcp.h"
#include "lwip/inet.h"
#include "lwip/tcp.h"
#include "jsmn.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

static const char webpage_html[] =
"<!DOCTYPE html>"
"<html>"
"<head>"
"<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
"<title>Board Status</title>"
"<style>"
"body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: #e9ecef; color: #495057; padding: 20px; }"
"h1 { color: #212529; border-bottom: 2px solid #adb5bd; padding-bottom: 10px; margin-bottom: 20px; }"
"h2 { color: #007bff; margin-top: 0; font-size: 1.25rem; margin-bottom: 15px; }"
".container { max-width: 900px; margin: 0 auto; }"
".main-content { display: flex; gap: 20px; flex-wrap: wrap; }"
".section { background: #ffffff; padding: 25px; margin-bottom: 25px; border-radius: 12px; box-shadow: 0 4px 12px rgba(0,0,0,0.1); border-left: 5px solid #007bff; transition: transform 0.2s; flex: 1; min-width: 350px; }"
".section:hover { transform: translateY(-3px); box-shadow: 0 6px 18px rgba(0,0,0,0.15); }"
".item-row { margin-bottom: 10px; display: flex; align-items: center; justify-content: space-between; padding: 5px 0; border-bottom: 1px solid #f8f9fa; }"
".item-row:last-child { border-bottom: none; }"
".status-label { display: flex; align-items: center; font-weight: 500; color: #495057; }"
".status-value-group { display: flex; align-items: center; }"
".led, .netled { width: 20px; height: 20px; border-radius: 50%; margin-right: 10px; vertical-align: middle; border: 2px solid #000; transition: background-color 0.3s, box-shadow 0.3s, transform 0.2s; }"
".led.on, .buttonLED.on, .netled.on { transform: scale(1.2); box-shadow: 0 0 8px currentColor; }"
".led.off, .buttonLED.off, .netled.off { transform: scale(1); box-shadow: none; }"
"button.toggle { padding: 8px 18px; margin-left: 10px; border-radius: 6px; background: #007bff; color: white; border: none; cursor: pointer; font-weight: 600; box-shadow: 0 2px 4px rgba(0, 123, 255, 0.4); transition: background-color 0.2s, box-shadow 0.2s, transform 0.1s; }"
"button.toggle:hover { background: #0056b3; box-shadow: 0 4px 8px rgba(0, 123, 255, 0.6); }"
"button.toggle:active { transform: translateY(1px); }"
".status-value { font-weight: 600; color: #212529; }"
"</style>"

"<script>"
"const GREEN_LED_ID='green';"
"const RED_LED_ID='red';"
"const YELLOW_LED_ID='yellow';"
"const BUTTON_ID='button';"
"let sseController = null;"

"function setLEDClassColor(el, state, color){"
"  if(state==1){ el.classList.add('on'); el.classList.remove('off'); el.style.backgroundColor=color; el.style.borderColor=color; }"
"  else { el.classList.add('off'); el.classList.remove('on'); el.style.backgroundColor='black'; el.style.borderColor='black'; }"
"}"

"function setNetLED(el, value){"
"  if(value==='0.0.0.0'){ el.classList.add('on'); el.classList.remove('off'); el.style.backgroundColor='#dc3545'; el.style.borderColor='#dc3545'; }"
"  else { el.classList.add('on'); el.classList.remove('off'); el.style.backgroundColor='#28a745'; el.style.borderColor='#28a745'; }"
"}"

"function setDhcpLED(el, state){"
"  let color;"
"  switch(Number(state)){ case 0: color='#dc3545'; break; case 10: color='#28a745'; break; default: color='#ffc107'; }"
"  el.classList.add('on'); el.classList.remove('off');"
"  el.style.backgroundColor=color; el.style.borderColor=color;"
"}"

"function dhcpStateToString(state){"
"  switch(Number(state)){"
"    case 0: return 'Off'; case 1: return 'Requesting'; case 2: return 'Init'; case 3: return 'Rebooting'; case 4: return 'Rebinding';"
"    case 5: return 'Renewing'; case 6: return 'Selecting'; case 7: return 'Informing'; case 8: return 'Checking'; case 9: return 'Permanent';"
"    case 10: return 'Bound'; case 11: return 'Releasing'; case 12: return 'Backing off'; default: return 'Unknown';"
"  }"
"}"

"function updateUI(data){"
"  if(data.green!==undefined){"
"    document.getElementById(GREEN_LED_ID).textContent=data.green;"
"    setLEDClassColor(document.getElementById('greenLED'), data.green, '#28a745');"
"  }"
"  if(data.red!==undefined){"
"    document.getElementById(RED_LED_ID).textContent=data.red;"
"    setLEDClassColor(document.getElementById('redLED'), data.red, '#dc3545');"
"  }"
"  if(data.yellow!==undefined){"
"    document.getElementById(YELLOW_LED_ID).textContent=data.yellow;"
"    setLEDClassColor(document.getElementById('yellowLED'), data.yellow, '#ffc107');"
"    document.getElementById('yellowBtn').textContent = data.yellow==1?'Turn Off':'Turn On';"
"  }"
"  if(data.button!==undefined){"
"    document.getElementById(BUTTON_ID).textContent=data.button;"
"    setLEDClassColor(document.getElementById('buttonLED'), data.button, '#007bff');"
"  }"
"  if(data.HeartbeatEnable!==undefined){"
"    const el=document.getElementById('heartbeatLED');"
"    document.getElementById('heartbeatEnable').textContent=data.HeartbeatEnable;"
"    if(data.HeartbeatEnable==1) setLEDClassColor(el,1,'#28a745');"
"    else setLEDClassColor(el,1,'#dc3545');"
"    document.getElementById('heartbeatBtn').textContent=data.HeartbeatEnable==1?'Disable':'Enable';"
"  }"
"  if(data.HeartbeatPeriod!==undefined){"
"    document.getElementById('heartbeatPeriodDisplay').textContent = data.HeartbeatPeriod.toFixed(2);"
"    document.getElementById('heartbeatPeriodInput').value = data.HeartbeatPeriod.toFixed(2);"
"  }"
"  if (data.SysTemp !== undefined) {"
"    document.getElementById('sysTemp').innerHTML = data.SysTemp.toFixed(1) + ' &deg;C';"
"  }"
"}"

"async function startSSE(){"
"  if(sseController){ try{sseController.cancel();}catch(e){} sseController=null; }"
"  try{"
"    const response=await fetch('/SystemStateStream',{method:'GET',headers:{'Accept':'text/event-stream','Cache-Control':'no-cache','X-Request-Type':'EventStream'}});"
"    if(!response.body) throw new Error('No body');"
"    const reader=response.body.getReader(); sseController=reader;"
"    const decoder=new TextDecoder(); let buffer='';"
"    while(true){"
"      const {done,value}=await reader.read(); if(done) break;"
"      buffer+=decoder.decode(value,{stream:true});"
"      let eventEnd;"
"      while((eventEnd=buffer.search(/\\r?\\n\\r?\\n/))!==-1){"
"        const rawEvent=buffer.slice(0,eventEnd);"
"        buffer=buffer.slice(eventEnd+(buffer.startsWith('\\r\\n\\r\\n')?4:2));"
"        const lines=rawEvent.split(/\\r?\\n/); let dataLines=[];"
"        for(const line of lines) if(line.startsWith('data:')) dataLines.push(line.slice(5).trim());"
"        if(dataLines.length>0){ try{ updateUI(JSON.parse(dataLines.join('\\n'))); } catch(e){} }"
"      }"
"    }"
"  }catch(e){}"
"  finally{ sseController=null; setTimeout(startSSE,5000); }"
"}"

"async function refreshNetworkStatus(){"
"  try{ const resp=await fetch('/NetworkInfo'); if(resp.ok){"
"    const data=await resp.json();"
"    const ip=data.ip||'0.0.0.0'; const netmask=data.netmask||'0.0.0.0'; const gw=data.gw||'0.0.0.0';"
"    document.getElementById('ip').textContent=ip;"
"    document.getElementById('netmask').textContent=netmask;"
"    document.getElementById('gw').textContent=gw;"
"    document.getElementById('link').textContent=data.link?'Up':'Down';"
"    document.getElementById('dhcp').textContent=(data.dhcp_state===255?'Disabled':dhcpStateToString(data.dhcp_state));"
"    setNetLED(document.getElementById('ipLED'), ip);"
"    setNetLED(document.getElementById('netmaskLED'), netmask);"
"    setNetLED(document.getElementById('gwLED'), gw);"
"    setLEDClassColor(document.getElementById('linkLED'), data.link?1:0, data.link?'#28a745':'#dc3545');"
"    setDhcpLED(document.getElementById('dhcpLED'), data.dhcp_state);"
"  }}catch(e){}"
"}"

"async function toggleYellow(){"
"  const el=document.getElementById(YELLOW_LED_ID);"
"  const newVal=el.textContent==='1'?0:1;"
"  await fetch('/LED',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({yellow:newVal})});"
"}"

"async function toggleHeartbeat(){"
"  const current=document.getElementById('heartbeatEnable').textContent;"
"  const newVal=current==='1'?0:1;"
"  await fetch('/heartbeatEnable',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({heartbeatEnable:newVal})});"
"}"

"async function setHeartbeatPeriod(){"
"  const val = parseFloat(document.getElementById('heartbeatPeriodInput').value);"
"  if(isNaN(val)) return;"
"  await fetch('/heartbeatPeriod',{method:'POST',headers:{'Content-Type':'application/json'},body: JSON.stringify({heartbeatPeriod: val})});"
"}"

"document.addEventListener('DOMContentLoaded', function(){"
"  document.getElementById('heartbeatPeriodInput').value='1.00';"
"  document.getElementById('heartbeatPeriodDisplay').textContent='1.00';"
"  document.getElementById('heartbeatPeriodInput').addEventListener('keydown', function(e){"
"    if(e.key==='Enter'){ setHeartbeatPeriod(); }"
"  });"
"});"

"(async()=>{"
"  try{ const resp=await fetch('/SystemState'); if(resp.ok) updateUI(await resp.json()); }"
"  catch(e){}"
"  await refreshNetworkStatus(); startSSE();"
"})();"

"setInterval(refreshNetworkStatus,5000);"
"</script>"

"</head>"
"<body>"
"<div class='container'>"
"<h1>Embedded Board Status</h1>"
"<div class='main-content'>"

"  <div class='section'>"
"    <h2>System Status</h2>"
"    <div class='item-row'><span class='status-label'><span id='greenLED' class='led green off'></span> Green LED:</span><span id='green' class='status-value'>0</span></div>"
"    <div class='item-row'><span class='status-label'><span id='redLED' class='led red off'></span> Red LED: Heartbeat</span><span id='red' class='status-value'>0</span></div>"
"    <div class='item-row'><span class='status-label'><span id='yellowLED' class='led yellow off'></span> Yellow LED:</span><span class='status-value-group'><button id='yellowBtn' class='toggle' onclick='toggleYellow()'>Turn On</button> <span id='yellow' class='status-value'>0</span></span></div>"
"    <div class='item-row'><span class='status-label'><span id='heartbeatLED' class='led heartbeat off'></span> Heartbeat Enable:</span><span class='status-value-group'><button id='heartbeatBtn' class='toggle' onclick='toggleHeartbeat()'>Enable</button> <span id='heartbeatEnable' class='status-value'>1</span></span></div>"
"    <div class='item-row'><span class='status-label'>Heartbeat Period 0.2-5 (s):</span><span class='status-value-group'><input id='heartbeatPeriodInput' type='number' step='0.01' min='0.2' max='5' placeholder='0.2–5' style='width:80px;' /><button id='heartbeatPeriodBtn' class='toggle' onclick='setHeartbeatPeriod()'>Set</button> <span id='heartbeatPeriodDisplay' class='status-value'>1.00</span></span></div>"
"    <div class='item-row'><span class='status-label'><span id='buttonLED' class='led buttonLED off'></span> On-Board Button:</span><span id='button' class='status-value'>0</span></div>"
"    <div class='item-row'><span class='status-label'>System Temperature:</span><span id='sysTemp' class='status-value'>--.- &deg;C</span></div>"
"  </div>"

"  <div class='section'>"
"    <h2>Network Info</h2>"
"    <div class='item-row'><span class='status-label'><span id='ipLED' class='netled off'></span> IP Address:</span><span id='ip' class='status-value'>0.0.0.0</span></div>"
"    <div class='item-row'><span class='status-label'><span id='netmaskLED' class='netled off'></span> Netmask:</span><span id='netmask' class='status-value'>0.0.0.0</span></div>"
"    <div class='item-row'><span class='status-label'><span id='gwLED' class='netled off'></span> Gateway:</span><span id='gw' class='status-value'>0.0.0.0</span></div>"
"    <div class='item-row'><span class='status-label'><span id='linkLED' class='netled off'></span> Ethernet Link:</span><span id='link' class='status-value'>Down</span></div>"
"    <div class='item-row'><span class='status-label'><span id='dhcpLED' class='netled off'></span> DHCP State:</span><span id='dhcp' class='status-value'>N/A</span></div>"
"  </div>"

"</div>"
"</div>"
"</body>"
"</html>";

/* -------------------------------------------------------------------------- */
/* Task handle                                                                */
/* -------------------------------------------------------------------------- */
osThreadId_t webapiTaskHandle;
extern struct netif gnetif;

/* -------------------------------------------------------------------------- */
/* Debug variables                                                            */
/* -------------------------------------------------------------------------- */
typedef struct {
    u32_t ip_addr;
    u32_t netmask;
    u32_t gw;
    u32_t netif_flags;
    u8_t link_up;
    u8_t dhcp_state;
    u32_t dhcp_tries;
} NetDebug_t;

static NetDebug_t net_debug;

/* -------------------------------------------------------------------------- */
/* SSE / Web client definitions                                               */
/* -------------------------------------------------------------------------- */
#define MAX_WEB_CLIENTS 4
#define MAX_CLIENT_CONNECTIONS (3 * MAX_WEB_CLIENTS)
#define POST_MAX_SIZE  512
#define MAX_JSON_TOKENS 16
#define ALLOWED_SUBNET "192.168.0"
#define MS_WAITFOR_ACK 2000
#define INCREMENTAL_UPDATE 0
#define FULL_UPDATE 1

typedef struct {
    struct tcp_pcb *pcb;
    int active;
    char post_buf[POST_MAX_SIZE];
    size_t post_len;
    size_t content_length;
    uint8_t is_sse;

    /* --- new fields for chunked HTTP send --- */
    const char *body;       // pointer to query message body being sent
    char sseBody[128];      // sse message body being sent
    size_t bodyNumItems;    // body number of items to send
    size_t bodyAckItems;    // body number of items ack by receiver
    size_t bodySentItems;   // body number of items sent to receiver
    char hdr[256];          // header buffer
    size_t hdrSentItems;    // header number items sent to receiver
    size_t hdrNumItems;     // header number of items to send
    size_t hdrAckItems;     // header number of items ack by receiver

    uint8_t greenLEDState;  // Green LED state
    uint8_t yellowLEDState; // Yellow LED state
    uint8_t redLEDState;    // Red LED state
    uint8_t buttonState;    // Button state

    float heartbeatPeriod;  // Heart beat period in seconds
    uint8_t heartbeatEnable;// Heart beat enable

    float sysTemp;          // System temperature
} web_client_t;

static web_client_t webClients[MAX_CLIENT_CONNECTIONS];

/** @brief Search for needle string in haystack string without being case sensitive
  * \param[in/out] const char *haystack - haystack string to search
  * \param[in/out] const char *needle   - needle string to find
  * @return Pointer to first instance of needle in haystack
  */
static char *my_strcasestr(const char *haystack, const char *needle) {
    if(!*needle) {
    	return (char *)haystack;
    }
    for(; *haystack; haystack++) {
        const char *h = haystack, *n = needle;
        while(*h && *n && tolower((unsigned char)*h) == tolower((unsigned char)*n)) {
        	h++; n++;
        }
        if(!*n) {
        	return (char *)haystack;
        }
    }
    return NULL;
}

/** @brief Close webClient connection
  * \param[in/out] web_client_t *client - webClient to close connection for
  */
static void close_client(web_client_t *client) {
    if (osMutexAcquire(webClientsMutex, osWaitForever) == osOK) {
        if(client->pcb) {
            tcp_arg(client->pcb, NULL);
            tcp_close(client->pcb);
        }
        client->active = 0;
        client->pcb = NULL;
        client->body = NULL;
        client->is_sse = 0;
        client->post_len = 0;
        client->content_length = 0;
        osMutexRelease(webClientsMutex);
    }
}

/** @brief Lwip callback when bytes sent in response to GET or POST are acknowledged by receiver
  *        Or called to begin response to GET or POST send
  * \param[in/out] void *arg            - web_client_t *client - The webClient
  * \param[in/out] struct tcp_pcb *tpcb - LWIP protocol control block
  * \param[in]     u16_t len            - Bytes acknowledged by webClient
  * @return lwip error code
  */
static err_t http_sent_callback(void *arg, struct tcp_pcb *tpcb, u16_t len)
{
    web_client_t *client = (web_client_t *)arg;
    if (!client || !client->active) return ERR_OK;

    err_t err;
    int chunk;

    // --- Track acknowledged bytes ---
    if (len > 0) {
        uint32_t hdrRemaining = client->hdrNumItems - client->hdrAckItems;
        if (len <= hdrRemaining) {
            client->hdrAckItems += len;
        } else {
            client->hdrAckItems = client->hdrNumItems;
            client->bodyAckItems += len - hdrRemaining;
        }
    }

    // --- Determine total bytes remaining to send ---
    uint32_t totalSent = client->hdrSentItems + client->bodySentItems;
    uint32_t totalSize = client->hdrNumItems + client->bodyNumItems;
    int remaining = totalSize - totalSent;
    if (remaining <= 0) {
    	// Check if sent items have been acknowledged
    	if ((client->hdrAckItems >= client->hdrNumItems) &&
    		(client->bodyAckItems >= client->bodyNumItems)) {
    		// All sent items have been acknowledged
        	close_client(client);
    	}
    	return ERR_OK; // nothing left to send
    }

    // --- Determine how much we can write now ---
    chunk = remaining;
    int sndbuf = tcp_sndbuf(tpcb);
    if (chunk > sndbuf) chunk = sndbuf;
    if (chunk <= 0) return ERR_OK; // cannot send anything now

    // --- Send header first if any remaining ---
    if (client->hdrSentItems < client->hdrNumItems) {
        int hdrRemaining = client->hdrNumItems - client->hdrSentItems;
        int hdrChunk = (hdrRemaining < chunk) ? hdrRemaining : chunk;

        err = tcp_write(tpcb, client->hdr + client->hdrSentItems, hdrChunk, TCP_WRITE_FLAG_COPY);
        if (err != ERR_OK) {
        	return err;
        }

        client->hdrSentItems += hdrChunk;
        chunk -= hdrChunk;
    }

    // --- Send body if there is remaining chunk space ---
    if (chunk > 0 && client->bodySentItems < client->bodyNumItems) {
        int bodyRemaining = client->bodyNumItems - client->bodySentItems;
        int bodyChunk = (bodyRemaining < chunk) ? bodyRemaining : chunk;

        err = tcp_write(tpcb, client->body + client->bodySentItems, bodyChunk, TCP_WRITE_FLAG_COPY);
        if (err != ERR_OK) {
        	return err;
        }

        client->bodySentItems += bodyChunk;
    }

    // --- Push data to LWIP ---
    if (ERR_OK != (err = tcp_output(tpcb))) {
    	return err;
    }

    return ERR_OK;
}

/** @brief Sends webClient response to GET/POST requests
  * \param[in/out] client - webClient
  * \param[in/out] status - HTTP status to give webClient
  * \param[in/out] ctype  - Content type
  * \param[in/out] body   - Content message body
  */
static void send_http_response(web_client_t *client,
                               const char *status,
                               const char *ctype,
                               const char *body)
{
    // Initialize body variables
    // Body items ack by receiver
    client->bodyAckItems = 0;
    // Body items sent to receiver
    client->bodySentItems = 0;
    // Body content
    client->body = body;
    // Body items to send
    client->bodyNumItems = (NULL == body) ? 0 : strlen(body);

    // Build header
    // Header items ack by receiver
    client->hdrAckItems = 0;
    // Header items sent to receiver
    client->hdrSentItems = 0;
    // Build header, populate number of items to send
    client->hdrNumItems = snprintf(client->hdr, sizeof(client->hdr),
                                    "%s\r\nContent-Type: %s\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",
                                    status, ctype, client->bodyNumItems);

    tcp_arg(client->pcb, client);
    tcp_sent(client->pcb, http_sent_callback);

    // Kick off sending immediately
    http_sent_callback(client, client->pcb, 0);
}

/** @brief Called to extract integer from json
  * \param[in/out] const char *json - The json source information
  * \param[in/out] jsmntok_t *tok   - The json token containing the integer
  * \param[in/out] int *value       - Integer converted
  * @return 0 = Success, 1 = Fail
  */
static int jsmn_get_int(const char *json, jsmntok_t *tok, int *value) {
    if(tok->type != JSMN_PRIMITIVE) return -1;
    int len = tok->end - tok->start;
    if(len <= 0 || len >= 16) return -1;
    char tmp[16];
    memcpy(tmp, json + tok->start, len);
    tmp[len] = '\0';
    char *endptr = NULL;
    *value = (int)strtol(tmp, &endptr, 10);
    if(endptr != tmp) {
        // Digits converted
        return 0;
    } else {
        // No digits converted
        return 1;
    }
}

/** @brief Called to extract float from json
  * \param[in/out] const char *json  - The json source information
  * \param[in/out] jsmntok_t *tok    - The json token containing the float
  * \param[in/out] float value       - Float converted
  * @return 0 = Success, 1 = Fail
  */
static int jsmn_get_float(const char *json, jsmntok_t *tok, float *value) {
    if(tok->type != JSMN_PRIMITIVE) return -1;
    int len = tok->end - tok->start;
    if(len <= 0 || len >= 16) return -1;
    char tmp[16];
    memcpy(tmp, json + tok->start, len);
    tmp[len] = '\0';
    char *endptr = NULL;
    *value = strtof(tmp, &endptr);
    if(endptr == tmp) return -1;
    if(endptr != tmp) {
        // Digits converted
        return 0;
    } else {
        // No digits converted
        return 1;
    }
}

/** @brief Called to extract float from json
  * \param[in/out] const char *json - The json source information
  * \param[in/out] jsmntok_t *tok   - JSON token searched
  * \param[in/out] const char *key  - key to find in token
  * @return 1 = Success, 0 = Fail
  */
static int jsmn_match_key(const char *json, jsmntok_t *tok, const char *key) {
    int len = tok->end - tok->start;
    return (tok->type == JSMN_STRING && (int)strlen(key) == len &&
            strncmp(json + tok->start, key, len) == 0);
}

/** @brief Called to extract int from json
  * \param[in/out] const char *json  - The json source information
  * \param[in/out] jsmntok_t *tokens - JSON tokens found in message
  * \param[in] int ntoks             - Number of json tokens found
  * \param[in/out] const char *key   - Find token with matching key
  * \param[in/out] int *out          - Integer found in token with matching key
  * @return 0 = Success, 1 = Fail
  */
static int jsmn_find_int_field(const char *json, jsmntok_t *tokens, int ntoks, const char *key, int *out) {
    if(ntoks < 1) return -1;
    if(tokens[0].type != JSMN_OBJECT) return -1;
    for(int i = 1; i < ntoks; i++) {
        if(jsmn_match_key(json, &tokens[i], key)) {
            int val_tok = i + 1;
            if(val_tok >= ntoks) {
                return 1;
            }
            return (int)jsmn_get_int(json, &tokens[val_tok], out);
        }
    }
    return 1;
}

/** @brief Called to extract float from json
  * \param[in/out] const char *json  - The json source information
  * \param[in/out] jsmntok_t *tokens - JSON tokens found in message
  * \param[in] int ntoks             - Number of json tokens found
  * \param[in/out] const char *key   - Find token with matching key
  * \param[in/out] float *out        - Float found in token with matching key
  * @return 0 = Success, 1 = Fail
  */
static int jsmn_find_float_field(const char *json, jsmntok_t *tokens, int ntoks, const char *key, float *out) {
    if(ntoks < 1) return -1;
    if(tokens[0].type != JSMN_OBJECT) return -1;
    for(int i = 1; i < ntoks; i++) {
        if(jsmn_match_key(json, &tokens[i], key)) {
            int val_tok = i + 1;
            if(val_tok >= ntoks) {
                return 1;
            }
            return (float)jsmn_get_float(json, &tokens[val_tok], out);
        }
    }
    return 1;
}

/** @brief Process POST message body for json tokens
  * \param[in/out] web_client_t *client - webClient that sent the POST
  */
static void process_post_body(web_client_t *client) {
    char *hdr_end = strstr(client->post_buf, "\r\n\r\n");
    if(!hdr_end) return;
    char *body = hdr_end + 4;

    jsmn_parser parser;
    jsmntok_t tokens[MAX_JSON_TOKENS];
    jsmn_init(&parser);
    int ntoks = jsmn_parse(&parser, body, strlen(body), tokens, MAX_JSON_TOKENS);
    if(ntoks < 1 || tokens[0].type != JSMN_OBJECT) {
        send_http_response(client, "HTTP/1.1 400 Bad Request", "text/plain", "Bad Request\n");
        return;
    }

    int yellow_val;
    int heartbeatEnable;
    float heartbeatPeriod;
    if(jsmn_find_int_field(body, tokens, ntoks, "yellow", &yellow_val) == 0) {
        if(!(yellow_val == 0 || yellow_val == 1)) {
            send_http_response(client, "HTTP/1.1 400 Bad Request", "text/plain", "Bad Request\n");
            return;
        }

        uint8_t cmdState = getLEDCommandState();
        uint8_t cmdNew = (yellow_val == 1) ? (cmdState | LED_YELLOW_MASK) : (cmdState & (~LED_YELLOW_MASK));
        if(cmdState != cmdNew) osMessageQueuePut(ledQueueHandle, &cmdNew, 0, 0);
        send_http_response(client, "HTTP/1.1 204 No Content", "text/plain", "");
        return;
    }
    else if (jsmn_find_int_field(body, tokens, ntoks, "heartbeatEnable", &heartbeatEnable) == 0) {
        if(!(heartbeatEnable == 0 || heartbeatEnable == 1)) {
            send_http_response(client, "HTTP/1.1 400 Bad Request", "text/plain", "Bad Request\n");
            return;
        }

        setHeartbeatEnable(heartbeatEnable);

        send_http_response(client, "HTTP/1.1 204 No Content", "text/plain", "");
        return;
    }
    else if (jsmn_find_float_field(body, tokens, ntoks, "heartbeatPeriod", &heartbeatPeriod) == 0) {
        if(heartbeatPeriod <= 0.000) {
            send_http_response(client, "HTTP/1.1 400 Bad Request", "text/plain", "Bad Request\n");
            return;
        }

        setHeartbeatPeriod(heartbeatPeriod);

        send_http_response(client, "HTTP/1.1 204 No Content", "text/plain", "");
        return;
    }
    send_http_response(client, "HTTP/1.1 400 Bad Request", "text/plain", "Bad Request\n");
}

/** @brief Called when server side event bytes sent are acknowledged by webClient
  *        Or called to begin SSE message send
  * \param[in/out] void *arg            - web_client_t *client - The webClient
  * \param[in/out] struct tcp_pcb *tpcb - LWIP protocol control block
  * \param[in]     u16_t len            - Bytes acknowledged by webClient
  * @return lwip error code
  */
static err_t sse_sent_callback(void *arg, struct tcp_pcb *tpcb, u16_t len)
{
    web_client_t *client = (web_client_t *)arg;
    if (!client || !client->active || !client->is_sse) return ERR_OK;

    err_t err;
    int chunk;

    // Determine total bytes remaining to send
    uint32_t totalSent = client->hdrSentItems + client->bodySentItems;
    uint32_t totalSize = client->hdrNumItems + client->bodyNumItems;
    int remaining = totalSize - totalSent;
    if (remaining <= 0) {
        // nothing left to send
    	return ERR_OK;
    }

    // Determine how much we can write now
    chunk = remaining;
    int sndbuf = tcp_sndbuf(tpcb);
    if (chunk > sndbuf) chunk = sndbuf;
    if (chunk <= 0) {
        // cannot send anything now
        return ERR_OK;
    }

    // Send header first if any remaining
    if (client->hdrSentItems < client->hdrNumItems) {
        int hdrRemaining = client->hdrNumItems - client->hdrSentItems;
        int hdrChunk = (hdrRemaining < chunk) ? hdrRemaining : chunk;

        err = tcp_write(tpcb, client->hdr + client->hdrSentItems, hdrChunk, TCP_WRITE_FLAG_COPY);
        if (err != ERR_OK) {
        	return err;
        }

        client->hdrSentItems += hdrChunk;
        chunk -= hdrChunk;
    }

    // Send body if there is remaining chunk space
    if (chunk > 0 && client->bodySentItems < client->bodyNumItems) {
        int bodyRemaining = client->bodyNumItems - client->bodySentItems;
        int bodyChunk = (bodyRemaining < chunk) ? bodyRemaining : chunk;
        err = tcp_write(tpcb, client->sseBody + client->bodySentItems, bodyChunk, TCP_WRITE_FLAG_COPY);
        if (err != ERR_OK) {
        	return err;
        }

        client->bodySentItems += bodyChunk;
    }

    // --- Push data to LWIP ---
    if (ERR_OK != (err = tcp_output(tpcb))) {
    	return err;
    }

    return ERR_OK;
}

/** @brief Called to build server side event message when a system state changes
  * \param[in/out] web_client_t *client - The webClient
  * \param[in]     uint8_t updateType   - INCREMENTAL_UPDATE 0, Or FULL_UPDATE 1
  */
void buildSSEMessage(web_client_t *client, uint8_t updateType)
{
    size_t offset = 0;
    int n;

    // Start the SSE message
    offset += snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset, "data: {");

    uint8_t cmdState = getLEDCommandState();
    uint8_t greenLEDState = (cmdState & LED_GREEN_MASK) ? 1 : 0;
    uint8_t yellowLEDState = ((cmdState & LED_YELLOW_MASK) == LED_YELLOW_MASK) ? 1 : 0;
    uint8_t redLEDState = ((cmdState & LED_RED_MASK) == LED_RED_MASK) ? 1 : 0;
    // Append fields only if changed
    if ((greenLEDState != client->greenLEDState) || (FULL_UPDATE == updateType)) {
        n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset,
                     "\"green\":%u,", greenLEDState);
        offset += n;
        client->greenLEDState = greenLEDState;
    }

    if ((yellowLEDState != client->yellowLEDState) || (FULL_UPDATE == updateType)) {
        n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset,
                     "\"yellow\":%u,", yellowLEDState);
        offset += n;
        client->yellowLEDState = yellowLEDState;
    }

    if ((redLEDState != client->redLEDState) || (FULL_UPDATE == updateType)) {
        n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset,
                     "\"red\":%u,", redLEDState);
        offset += n;
        client->redLEDState = redLEDState;
    }

    uint8_t buttonState = getButtonState();
    if ((buttonState != client->buttonState) || (FULL_UPDATE == updateType)) {
        n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset,
                     "\"button\":%u,", buttonState);
        offset += n;
        client->buttonState = buttonState;
    }

    uint8_t heartbeatEnable = getHeartbeatEnable();
    if ((heartbeatEnable != client->heartbeatEnable) || (FULL_UPDATE == updateType)) {
        n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset,
                     "\"HeartbeatEnable\":%u,", heartbeatEnable);
        offset += n;
        client->heartbeatEnable = heartbeatEnable;
    }

    float heartbeatPeriod = getHeartbeatPeriod();
    if ((heartbeatPeriod != client->heartbeatPeriod) || (FULL_UPDATE == updateType)) {
        n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset,
                     "\"HeartbeatPeriod\":%.2f,", heartbeatPeriod);
        offset += n;
        client->heartbeatPeriod = heartbeatPeriod;
    }

    float sysTemp = getSystemTemperature();
    if ((sysTemp != client->sysTemp) || (FULL_UPDATE == updateType)) {
        n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset,
                     "\"SysTemp\":%.2f,", sysTemp);
        offset += n;
        client->sysTemp = sysTemp;
    }

    // Remove trailing comma if needed
    if (offset > 0 && client->sseBody[offset - 1] == ',') {
        client->sseBody[offset - 1] = '\0';  // overwrite last comma
        offset--;
    }

    // Close JSON and add SSE termination
    n = snprintf(client->sseBody + offset, sizeof(client->sseBody) - offset, "}\n\n");
    offset += n;

    // Store total length
    client->bodyNumItems = offset;

    // Reset variables
    client->bodyAckItems  = 0;
    client->bodySentItems = 0;
}

/** @brief Called by WebAPITask when system state changes, to build server side event messages to update specified webClient
  * \param[in/out] web_client_t *client - The webClient
  * \param[in/out] struct tcp_pcb *tpcb - LWIP protocol control block
  * @return lwip error code
  */
static err_t update_sse_clients(web_client_t *client, struct tcp_pcb *tpcb) {
	if (!client->active || !client->is_sse) return ERR_MEM;
	uint8_t skip = 0;

	if ((client->hdrSentItems == client->hdrNumItems) && (client->bodySentItems == client->bodyNumItems)) {
        buildSSEMessage(client, INCREMENTAL_UPDATE);
        // Calling tcp core outside of callback requires the core lock
        LOCK_TCPIP_CORE();
        sse_sent_callback(client, tpcb, 0);
        UNLOCK_TCPIP_CORE();
	}
	else {
	    skip++;
	}

    return ERR_OK;
}

/** @brief Called by lwip when an error occurs with a webClient connection
  * \param[in/out] void *arg - web_client_t *client - The webClient
  * \param[in] err_t err     - lwip error code
  */
static void tcp_err_callback(void *arg, err_t err) {
    web_client_t *client = (web_client_t *)arg;
    if(client) close_client(client);
}

/** @brief Called by lwip (via recv_callback) when a webClient requests GET /SystemStateStream
  * \param[in/out] void *arg - web_client_t *client - The webClient
  */
static void add_sse_client(web_client_t *client) {
	if (!client || !client->active) return;
    const char *hdr = "HTTP/1.1 200 OK\r\n"
                      "Content-Type: text/event-stream\r\n"
                      "Cache-Control: no-cache\r\n"
                      "Connection: keep-alive\r\n\r\n";

	// Indicate client is receiving server side events
    client->is_sse = 1;
    // Build header
    // Header items ack by receiver
    client->hdrAckItems = 0;
    // Body items sent to receiver
    client->hdrSentItems = 0;
    // Build header, populate number of items to send
    client->hdrNumItems = snprintf(client->hdr, sizeof(client->hdr), "%s", hdr);

    buildSSEMessage(client, FULL_UPDATE);
    // Setup callback arg
    tcp_arg(client->pcb, client);
    // Setup sent callback
    tcp_sent(client->pcb, sse_sent_callback);
    // Kick off sending immediately
    sse_sent_callback(client, client->pcb, 0);
}

/** @brief Called by lwip when we receive a webClient GET or POST message
  * \param[in/out] void *arg            - web_client_t *client - The webClient
  * \param[in/out] struct tcp_pcb *tpcb - LWIP protocol control block
  * \param[in] err_t err                - lwip error code
  * @return lwip error code
  */
static err_t recv_callback(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err)
{
    web_client_t *client = (web_client_t *)arg;
    if(!client) return ERR_OK;

    if(!p) {  // connection closed by peer
        close_client(client);
        return ERR_OK;
    }

    if(client->post_len + p->len > POST_MAX_SIZE) {
        send_http_response(client, "HTTP/1.1 413 Payload Too Large", "text/plain", "413 Payload Too Large\n");
        pbuf_free(p);
        close_client(client);
        return ERR_OK;
    }

    memcpy(client->post_buf + client->post_len, p->payload, p->len);
    client->post_len += p->len;
    client->post_buf[client->post_len] = '\0';
    pbuf_free(p);

    char *hdr_end = strstr(client->post_buf, "\r\n\r\n");
    if(!hdr_end) return ERR_OK;

    // ----------------- Handle GET -----------------
    if(strncmp(client->post_buf, "GET ", 4) == 0) {
        if(strncmp(client->post_buf, "GET /SystemStateStream", 22) == 0) {
        	add_sse_client(client);
        }
        else if(strncmp(client->post_buf, "GET /SystemState", 16) == 0) {
            char body[128];
            uint8_t cmdState = getLEDCommandState();
            uint8_t greenLEDState = (cmdState & LED_GREEN_MASK) ? 1 : 0;
            uint8_t yellowLEDState = ((cmdState & LED_YELLOW_MASK) == LED_YELLOW_MASK) ? 1 : 0;
            uint8_t redLEDState = ((cmdState & LED_RED_MASK) == LED_RED_MASK) ? 1 : 0;
            snprintf(body, sizeof(body), "{\"green\":%u,\"yellow\":%u,\"red\":%u,\"button\":%u,\"HeartbeatEnable\":%u,\"HeartbeatPeriod\":%.2f,\"SysTemp\":%.2f}\n",
                     greenLEDState, yellowLEDState, redLEDState, getButtonState(), getHeartbeatEnable(), getHeartbeatPeriod(), getSystemTemperature());
            send_http_response(client, "HTTP/1.1 200 OK", "application/json", body);
        }
        else if(strncmp(client->post_buf, "GET /NetworkInfo", 10) == 0) {
            char body[256], ipbuf[16], maskbuf[16], gwbuf[16];
            ip4addr_ntoa_r(netif_ip_addr4(&gnetif), ipbuf, sizeof(ipbuf));
            ip4addr_ntoa_r(netif_ip_netmask4(&gnetif), maskbuf, sizeof(maskbuf));
            ip4addr_ntoa_r(netif_ip_gw4(&gnetif), gwbuf, sizeof(gwbuf));
            u8_t link = (gnetif.flags & NETIF_FLAG_LINK_UP) ? 1 : 0;
            snprintf(body, sizeof(body),
                     "{\"ip\":\"%s\",\"netmask\":\"%s\",\"gw\":\"%s\",\"flags\":\"%08lX\",\"link\":\"%u\",\"dhcp_state\":\"%u\",\"dhcp_tries\":\"%lu\"}\n",
                     ipbuf, maskbuf, gwbuf,
                     (unsigned long)gnetif.flags,
                     link,
                     net_debug.dhcp_state,
                     (unsigned long)net_debug.dhcp_tries);
            send_http_response(client, "HTTP/1.1 200 OK", "application/json", body);
        }
        else if(strncmp(client->post_buf, "GET /", 5) == 0) {
            send_http_response(client, "HTTP/1.1 200 OK", "text/html", webpage_html);
        }
        else {
            send_http_response(client, "HTTP/1.1 404 Not Found", "text/plain", "404 Not Found\n");
        }
    }

    // ----------------- Handle POST -----------------
    else if(strncmp(client->post_buf, "POST ", 5) == 0) {
        if((0 == strncmp(client->post_buf, "POST /LED", 9)) ||
           (0 == strncmp(client->post_buf, "POST /heartbeatEnable", 21)) ||
           (0 == strncmp(client->post_buf, "POST /heartbeatPeriod", 21))) {
            if(client->content_length == 0) {
                char *cl = my_strcasestr(client->post_buf, "Content-Length:");
                if(cl) {
                    cl += 15;
                    while(*cl && isspace((unsigned char)*cl)) cl++;
                    char *endptr = NULL;
                    long val = strtol(cl, &endptr, 10);
                    if(endptr != cl && val >= 0) {
                        if(val > POST_MAX_SIZE) {
                            send_http_response(client, "HTTP/1.1 413 Payload Too Large",
                                               "text/plain", "413 Payload Too Large\n");
                            close_client(client);
                            return ERR_OK;
                        }
                        client->content_length = (int)val;
                    } else client->content_length = POST_MAX_SIZE;
                }
            }

            int body_len = client->post_len - (hdr_end - client->post_buf + 4);
            if(body_len >= client->content_length && client->content_length > 0) {
                process_post_body(client);
            }
        }
        else {
            send_http_response(client, "HTTP/1.1 404 Not Found", "text/plain", "404 Not Found\n");
        }
    }

    // ----------------- Other methods -----------------
    else {
        send_http_response(client, "HTTP/1.1 405 Method Not Allowed", "text/plain", "405 Method Not Allowed\n");
    }

    return ERR_OK;
}

/** @brief Called by lwip when a webClient establishes a new connection
  * \param[in/out] void *arg            - web_client_t *client - The webClient
  * \param[in/out] struct tcp_pcb *tpcb - LWIP protocol control block
  * \param[in] err_t err                - lwip error code
  * @return lwip error code
  */
static err_t accept_callback(void *arg, struct tcp_pcb *new_pcb, err_t err)
{
    (void)arg;
    char ipbuf[68];

    ip4addr_ntoa_r(&new_pcb->remote_ip, ipbuf, sizeof(ipbuf));
    if (strstr(ipbuf, ALLOWED_SUBNET) != NULL) {
        if (osMutexAcquire(webClientsMutex, osWaitForever) == osOK) {
            for(int i = 0; i < MAX_CLIENT_CONNECTIONS; i++) {
                web_client_t *client = &webClients[i];
                if(!client->active) {
                    client->pcb = new_pcb;
                    client->active = 1;
                    client->post_len = 0;
                    client->content_length = 0;
                    client->is_sse = 0;

                    // --- Initialize HTTP send state ---
                    client->body = NULL;
                    client->bodyNumItems = 0;
                    client->bodySentItems = 0;
                    client->bodyAckItems = 0;
                    client->hdrNumItems = 0;
                    client->hdrSentItems = 0;
                    client->hdrAckItems = 0;

                    tcp_arg(new_pcb, client);
                    tcp_recv(new_pcb, recv_callback);
                    tcp_err(new_pcb, tcp_err_callback);
                    // Release the mutex
                    osMutexRelease(webClientsMutex);
                    return ERR_OK;
                } // active
            } // For
            // Release the mutex
            osMutexRelease(webClientsMutex);
            // No free slots
            tcp_close(new_pcb);
        }
        else {
            // Can't get the mutex
            tcp_close(new_pcb);
        }
    }
    else {
        // Foreign IP connecting
        tcp_close(new_pcb);
    }
    return ERR_OK;
}

/** @brief WebAPITask - Provide web services to clients
  * \param[in/out] void *argument - NULL
  */
void WebAPITask(void *argument) {
    (void)argument;
    uint8_t notify = 0;
    int i = 0;

    while(1) {
        net_debug.link_up = (gnetif.flags & NETIF_FLAG_LINK_UP) ? 1 : 0;
        net_debug.ip_addr = gnetif.ip_addr.addr;
        net_debug.netmask = gnetif.netmask.addr;
        net_debug.gw      = gnetif.gw.addr;
#if LWIP_DHCP
        struct dhcp *dhcp = netif_dhcp_data(&gnetif);
        if(dhcp){ net_debug.dhcp_state=dhcp->state; net_debug.dhcp_tries=dhcp->tries; }
        else{ net_debug.dhcp_state=0; net_debug.dhcp_tries=0; }
#else
        net_debug.dhcp_state = 0; net_debug.dhcp_tries = 0;
#endif
        if(net_debug.link_up && !ip4_addr_isany_val(gnetif.ip_addr)) break;
        osDelay(100);
    }

    // Calling tcp core outside of callback requires the core lock
    LOCK_TCPIP_CORE();

    struct tcp_pcb *pcb = tcp_new();
    if(!pcb) for(;;) osDelay(1000);

    tcp_bind(pcb, IP4_ADDR_ANY, 80);
    pcb = tcp_listen(pcb);
    tcp_accept(pcb, accept_callback);

    UNLOCK_TCPIP_CORE();

    while(1) {
        // Wait for hardware state change notifications
        if (updateWebClientsQueueHandle && osMessageQueueGet(updateWebClientsQueueHandle, &notify, NULL, osWaitForever) == osOK) {
            for (i = 0; i < MAX_CLIENT_CONNECTIONS; i++) {
                web_client_t *client = &webClients[i];
                update_sse_clients(client, client->pcb);
            }
        }
    }
}
