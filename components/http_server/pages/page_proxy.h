/* TCP Proxy page templates */
#ifndef PAGE_PROXY_H
#define PAGE_PROXY_H

/* Proxy page: status + form. Placeholders (in order):
 *   %s  - status text ("running" / "stopped")
 *   %u  - listen port
 *   %s  - target IP
 *   %u  - target port
 *   %s  - extra message (e.g. "saved" or empty)
 */
#define PROXY_PAGE "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=0'>\
<meta charset='UTF-8'>\
<title>TCP Proxy</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
* { box-sizing: border-box; margin: 0; padding: 0; }\
body {\
font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif;\
background: linear-gradient(135deg, #1a1d21 0%%, #22262b 100%%);\
color: #e0e0e0; padding: 1rem; min-height: 100vh; line-height: 1.6;\
}\
h1 { font-size: 1.5rem; font-weight: 600; color: #7eb8d4; margin-bottom: 1rem; text-shadow: 0 0 20px rgba(126, 184, 212, 0.3); }\
#container { max-width: 600px; margin: 0 auto; padding: 1.5rem; background: rgba(26, 29, 33, 0.9); border-radius: 16px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.4); }\
.status { padding: 0.75rem 1rem; border-radius: 8px; margin: 1rem 0; font-weight: 600; }\
.status.on  { background: rgba(76, 175, 80, 0.15); color: #4caf50; border: 1px solid rgba(76, 175, 80, 0.3); }\
.status.off { background: rgba(244, 67, 54, 0.15); color: #f44336; border: 1px solid rgba(244, 67, 54, 0.3); }\
label { display: block; margin: 0.75rem 0 0.25rem; font-size: 0.9rem; color: #aaa; }\
input { width: 100%%; padding: 0.6rem; border-radius: 6px; border: 1px solid rgba(126, 184, 212, 0.2); background: rgba(22, 27, 34, 0.6); color: #e0e0e0; font-size: 1rem; }\
input:focus { outline: none; border-color: #7eb8d4; }\
.row { display: flex; gap: 1rem; margin-top: 1rem; }\
.row > * { flex: 1; }\
.btn { display: inline-block; padding: 0.75rem 1.5rem; border-radius: 8px; text-decoration: none; font-size: 0.95rem; font-weight: 600; text-align: center; border: none; cursor: pointer; }\
.btn-primary { background: linear-gradient(135deg, #2d6a8f 0%%, #1e4d6b 100%%); color: #fff; }\
.btn-start  { background: #2e7d32; color: #fff; }\
.btn-stop   { background: #c62828; color: #fff; }\
.btn-home   { background: rgba(126, 184, 212, 0.15); color: #7eb8d4; border: 1px solid rgba(126, 184, 212, 0.3); }\
.msg { color: #8bc34a; font-size: 0.9rem; margin: 0.5rem 0; }\
.hint { color: #888; font-size: 0.8rem; margin-top: 0.25rem; }\
</style>\
<body>\
<div id='container'>\
<div style='display: flex; align-items: center; margin-bottom: 0.5rem;'>\
<a href='/' style='display: inline-block; margin-right: 1rem;'><img src='/favicon.png' alt='Home' style='width: 64px; height: 64px; border: none;'></a>\
<h1 style='margin: 0;'>TCP Proxy</h1>\
</div>\
<p class='hint'>Прозрачный TCP-туннель: браузер → ESP32 → роутер клиента.</p>\
<div class='status %s'>Status: %s</div>\
<p class='hint'>Gateway (upstream): <b>%s</b></p>\
%s\
<form method='GET' action='/proxy'>\
<label>Listen port (ESP32)</label>\
<input name='lport' value='%u' inputmode='numeric'>\
<label>Target IP (роутер клиента)</label>\
<input name='tip' value='%s' inputmode='decimal'>\
<label>Target port</label>\
<input name='tport' value='%u' inputmode='numeric'>\
<div class='row'>\
<button class='btn btn-primary' type='submit' name='save' value='1'>💾 Save</button>\
</div>\
</form>\
<div class='row' style='margin-top: 1rem;'>\
<a class='btn btn-start' href='/proxy?start=1'>▶ Start</a>\
<a class='btn btn-stop'  href='/proxy?stop=1'>⏹ Stop</a>\
<a class='btn btn-primary' href='/proxy/open'>🌐 Открыть роутер</a>\
</div>\
<div style='margin-top: 2rem; text-align: center;'>\
<a class='btn btn-home' href='/'>🏠 Home</a>\
</div>\
</div>\
</body>\
</html>\
"

#endif /* PAGE_PROXY_H */
