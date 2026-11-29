/* Console page templates */
#ifndef PAGE_CONSOLE_H
#define PAGE_CONSOLE_H

#define CONSOLE_PAGE "<html>\
<head>\
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=0'>\
<meta charset='UTF-8'>\
<title>Console</title>\
<link rel='icon' href='favicon.png'>\
</head>\
<style>\
* { box-sizing: border-box; margin: 0; padding: 0; }\
body { font-family: monospace; background: #1a1d21; color: #00ff00; padding: 1rem; height: 100vh; display: flex; flex-direction: column; }\
#header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 1rem; }\
h1 { font-size: 1.2rem; color: #7eb8d4; }\
#terminal { flex: 1; background: #000; border: 1px solid #333; padding: 0.5rem; overflow-y: auto; white-space: pre-wrap; word-wrap: break-word; font-size: 0.9rem; }\
#input-area { display: flex; margin-top: 1rem; }\
input[type='text'] { flex: 1; padding: 0.5rem; background: #222; color: #00ff00; border: 1px solid #444; font-family: monospace; font-size: 1rem; }\
button { padding: 0.5rem 1rem; background: #2d6a8f; color: white; border: none; cursor: pointer; font-weight: bold; }\
.btn-home { background: #444; color: #ccc; text-decoration: none; padding: 0.5rem; border-radius: 4px; font-size: 0.8rem; }\
</style>\
<body>\
<div id='header'>\
<h1>Console (RS-232)</h1>\
<a class='btn-home' href='/'>Home</a>\
</div>\
<div id='terminal'></div>\
<div id='input-area'>\
<input type='text' id='cmd' placeholder='Enter command...' autocomplete='off'>\
<button onclick='sendCmd()'>Send</button>\
</div>\
<script>\
var term = document.getElementById('terminal');\
var ws = new WebSocket('ws://' + location.host + '/ws/console');\
ws.onmessage = function(event) {\
    term.textContent += event.data;\
    term.scrollTop = term.scrollHeight;\
};\
ws.onopen = function() {\
    term.textContent += '[Connected to UART]\\n';\
};\
ws.onclose = function() {\
    term.textContent += '[Disconnected]\\n';\
};\
function sendCmd() {\
    var input = document.getElementById('cmd');\
    if (ws.readyState === WebSocket.OPEN) {\
        ws.send(input.value + '\\r\\n');\
        input.value = '';\
    }\
}\
document.getElementById('cmd').addEventListener('keypress', function(e) {\
    if (e.key === 'Enter') sendCmd();\
});\
</script>\
</body>\
</html>\
"

#endif /* PAGE_CONSOLE_H */
