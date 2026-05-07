#include "thread_web.h"

// ─── Générer le JSON des données ─────────────────────────
void generer_json(char* buffer, int max_size) {
    pthread_mutex_lock(&shared.mutex);

    MetricMessage agents_copy[MAX_AGENTS];
    int           connectes[MAX_AGENTS];
    time_t        last_update[MAX_AGENTS];
    Alerte        alertes_copy[MAX_ALERTES];
    int           nb_alertes = shared.nb_alertes;
    float         hist_cpu[MAX_AGENTS][MAX_HISTORIQUE];
    float         hist_mem[MAX_AGENTS][MAX_HISTORIQUE];
    int           hist_idx[MAX_AGENTS];

    memcpy(agents_copy,  shared.agents,
           sizeof(agents_copy));
    memcpy(connectes,    shared.agent_connecte,
           sizeof(connectes));
    memcpy(last_update,  shared.last_update,
           sizeof(last_update));
    memcpy(alertes_copy, shared.alertes,
           nb_alertes * sizeof(Alerte));
    memcpy(hist_cpu, shared.historique_cpu,
           sizeof(hist_cpu));
    memcpy(hist_mem, shared.historique_mem,
           sizeof(hist_mem));
    memcpy(hist_idx, shared.hist_index,
           sizeof(hist_idx));

    pthread_mutex_unlock(&shared.mutex);

    char tmp[16384];
    int  pos = 0;

    pos += snprintf(tmp + pos, sizeof(tmp) - pos,
                    "{\"agents\":[");

    for (int i = 0; i < MAX_AGENTS; i++) {
        char ts[32] = "---";
        if (connectes[i] && last_update[i] > 0) {
            struct tm* t = localtime(&last_update[i]);
            strftime(ts, 32, "%H:%M:%S", t);
        }

        int actif = 0;
        if (connectes[i]) {
            time_t now = time(NULL);
            actif = (now - last_update[i]) <= 10;
        }

        pos += snprintf(tmp + pos, sizeof(tmp) - pos,
            "{"
            "\"id\":%d,"
            "\"connecte\":%d,"
            "\"actif\":%d,"
            "\"last_update\":\"%s\","
            "\"cpu\":%.1f,"
            "\"mem\":%.1f,"
            "\"temp\":%.1f,"
            "\"disk\":%.1f,"
            "\"network\":%.1f,"
            "\"process\":%d,",
            i + 1, connectes[i], actif, ts,
            agents_copy[i].cpu_percent,
            agents_copy[i].mem_percent,
            agents_copy[i].temperature,
            agents_copy[i].disk_percent,
            agents_copy[i].network_kbps,
            agents_copy[i].process_count
        );

        // Historique CPU
        pos += snprintf(tmp + pos, sizeof(tmp) - pos,
                        "\"hist_cpu\":[");
        int start = hist_idx[i];
        for (int j = 0; j < MAX_HISTORIQUE; j++) {
            int k = (start + j) % MAX_HISTORIQUE;
            pos += snprintf(tmp + pos,
                           sizeof(tmp) - pos,
                           "%.1f%s",
                           hist_cpu[i][k],
                           j < MAX_HISTORIQUE-1
                           ? "," : "");
        }
        pos += snprintf(tmp + pos, sizeof(tmp) - pos,
                        "],");

        // Historique MEM
        pos += snprintf(tmp + pos, sizeof(tmp) - pos,
                        "\"hist_mem\":[");
        for (int j = 0; j < MAX_HISTORIQUE; j++) {
            int k = (start + j) % MAX_HISTORIQUE;
            pos += snprintf(tmp + pos,
                           sizeof(tmp) - pos,
                           "%.1f%s",
                           hist_mem[i][k],
                           j < MAX_HISTORIQUE-1
                           ? "," : "");
        }
        pos += snprintf(tmp + pos, sizeof(tmp) - pos,
                        "]}%s",
                        i < MAX_AGENTS-1 ? "," : "");
    }

    pos += snprintf(tmp + pos, sizeof(tmp) - pos,
                    "],\"alertes\":[");

    int start_a = nb_alertes > 10 ?
                  nb_alertes - 10 : 0;
    for (int i = start_a; i < nb_alertes; i++) {
        pos += snprintf(tmp + pos, sizeof(tmp) - pos,
            "{\"agent_id\":%d,"
            "\"message\":\"%s\","
            "\"timestamp\":\"%s\"}%s",
            alertes_copy[i].agent_id,
            alertes_copy[i].message,
            alertes_copy[i].timestamp,
            i < nb_alertes - 1 ? "," : "");
    }

    pos += snprintf(tmp + pos, sizeof(tmp) - pos,
                    "],\"nb_alertes\":%d}",
                    nb_alertes);

    strncpy(buffer, tmp, max_size - 1);
}
// ─── Générer la page HTML complète ───────────────────────
void generer_html(char* buffer, int max_size) {
    snprintf(buffer, max_size,
"<!DOCTYPE html>\n"
"<html lang='fr'><head>\n"
"<meta charset='UTF-8'>\n"
"<title>Mini Monitor</title>\n"
"<style>\n"
"*{margin:0;padding:0;box-sizing:border-box;}\n"
"body{background:#0a0e1a;color:#e0e0e0;\n"
"font-family:Arial,sans-serif;padding:20px;}\n"
"h1{text-align:center;color:#00d4ff;font-size:2em;\n"
"text-shadow:0 0 20px #00d4ff;margin-bottom:5px;}\n"
"#heure{text-align:center;color:#888;\n"
"margin-bottom:15px;font-size:0.9em;}\n"
".stats-bar{display:flex;gap:15px;\n"
"justify-content:center;margin-bottom:20px;}\n"
".chip{background:#1a1d2e;border-radius:20px;\n"
"padding:6px 16px;font-size:0.85em;\n"
"border:1px solid #2a2d3e;}\n"
".chip span{color:#00d4ff;font-weight:bold;}\n"
".grid{display:grid;\n"
"grid-template-columns:repeat(3,1fr);\n"
"gap:15px;margin-bottom:20px;}\n"
".card{background:#1a1d2e;border-radius:12px;\n"
"padding:18px;border:1px solid #2a2d3e;\n"
"transition:transform 0.2s;}\n"
".card:hover{transform:translateY(-3px);}\n"
".card h2{font-size:0.95em;margin-bottom:12px;\n"
"display:flex;align-items:center;gap:8px;}\n"
".dot{width:12px;height:12px;border-radius:50%;\n"
"display:inline-block;}\n"
".online{background:#00ff88;\n"
"box-shadow:0 0 8px #00ff88;}\n"
".offline{background:#ff4444;}\n"
".inactive{background:#ffaa00;}\n"
".metric{margin-bottom:10px;}\n"
".mh{display:flex;justify-content:space-between;\n"
"margin-bottom:3px;font-size:0.8em;color:#aaa;}\n"
".mv{font-weight:bold;}\n"
".v-ok{color:#00ff88;}\n"
".v-warn{color:#ffaa00;}\n"
".v-crit{color:#ff4444;\n"
"animation:blink 1s infinite;}\n"
"@keyframes blink{\n"
"0%%,100%%{opacity:1;}50%%{opacity:0.3;}}\n"
".bar-bg{background:#0f1117;border-radius:6px;\n"
"height:8px;overflow:hidden;margin-bottom:2px;}\n"
".bar{height:8px;border-radius:6px;\n"
"transition:width 0.5s,background 0.5s;}\n"
".b-ok{background:linear-gradient(\n"
"90deg,#00ff88,#00d4ff);}\n"
".b-warn{background:linear-gradient(\n"
"90deg,#ffaa00,#ff6600);}\n"
".b-crit{background:linear-gradient(\n"
"90deg,#ff4444,#ff0066);\n"
"box-shadow:0 0 6px #ff4444;}\n"
".chart-box{margin-top:12px;\n"
"border-top:1px solid #2a2d3e;padding-top:10px;}\n"
".chart-title{font-size:0.75em;color:#888;\n"
"margin-bottom:5px;}\n"
"canvas{width:100%%;height:60px;display:block;\n"
"border-radius:6px;background:#0f1117;}\n"
".maj{font-size:0.75em;color:#555;\n"
"margin-top:8px;}\n"
".no-data{color:#555;text-align:center;\n"
"padding:20px;font-size:0.9em;}\n"
".alertes-box{background:#1a1d2e;\n"
"border-radius:12px;padding:18px;\n"
"border:1px solid #2a2d3e;\n"
"margin-bottom:15px;}\n"
".alertes-box h2{color:#ff4444;\n"
"margin-bottom:12px;font-size:1em;\n"
"display:flex;align-items:center;gap:8px;}\n"
".badge{background:#ff4444;color:white;\n"
"border-radius:12px;padding:2px 8px;\n"
"font-size:0.75em;}\n"
".alerte-item{background:#1a0505;\n"
"border-left:3px solid #ff4444;\n"
"padding:8px 12px;margin:5px 0;\n"
"border-radius:0 6px 6px 0;font-size:0.85em;\n"
"animation:slide 0.3s ease;}\n"
"@keyframes slide{\n"
"from{transform:translateX(-8px);opacity:0;}\n"
"to{transform:translateX(0);opacity:1;}}\n"
".ts{color:#00d4ff;margin-right:6px;}\n"
".ag{color:#ffaa00;margin-right:6px;\n"
"font-weight:bold;}\n"
".ok-msg{color:#00ff88;text-align:center;\n"
"padding:15px;font-size:0.9em;}\n"
".footer{text-align:center;color:#444;\n"
"font-size:0.8em;margin-top:10px;}\n"
"#cnt{color:#00d4ff;font-weight:bold;}\n"
".stats-section{background:#1a1d2e;\n"
"border-radius:12px;padding:18px;\n"
"border:1px solid #2a2d3e;margin-bottom:15px;}\n"
".stats-section h2{color:#00d4ff;\n"
"margin-bottom:12px;font-size:1em;}\n"
".stats-grid{display:grid;\n"
"grid-template-columns:repeat(4,1fr);gap:10px;}\n"
".stat-card{background:#0f1117;\n"
"border-radius:8px;padding:12px;\n"
"text-align:center;}\n"
".stat-val{font-size:1.4em;font-weight:bold;\n"
"color:#00d4ff;}\n"
".stat-label{font-size:0.75em;color:#888;\n"
"margin-top:4px;}\n"
"</style></head><body>\n"
"<h1>🖥️ Mini Monitor</h1>\n"
"<div id='heure'>Chargement...</div>\n"
"<div class='stats-bar'>\n"
"<div class='chip'>En ligne: "
"<span id='nb-online'>0</span></div>\n"
"<div class='chip'>Alertes: "
"<span id='nb-al'>0</span></div>\n"
"<div class='chip'>Refresh: "
"<span id='cnt'>2</span>s</div>\n"
"</div>\n"

"<!-- Stats globales -->\n"
"<div class='stats-section'>\n"
"<h2>📊 Statistiques Globales</h2>\n"
"<div class='stats-grid'>\n"
"<div class='stat-card'>\n"
"<div class='stat-val' id='s-online'>0</div>\n"
"<div class='stat-label'>Agents en ligne</div>\n"
"</div>\n"
"<div class='stat-card'>\n"
"<div class='stat-val' id='s-cpu'>0%%</div>\n"
"<div class='stat-label'>CPU Max</div>\n"
"</div>\n"
"<div class='stat-card'>\n"
"<div class='stat-val' id='s-temp'>0°C</div>\n"
"<div class='stat-label'>Temp Max</div>\n"
"</div>\n"
"<div class='stat-card'>\n"
"<div class='stat-val' id='s-alertes'>0</div>\n"
"<div class='stat-label'>Total Alertes</div>\n"
"</div>\n"
"</div></div>\n"

"<div class='grid' id='grid'>Chargement...</div>\n"

"<div class='alertes-box'>\n"
"<h2>🚨 Alertes Critiques\n"
"<span class='badge' id='badge'>0</span></h2>\n"
"<div id='alertes'>Chargement...</div>\n"
"</div>\n"
"<div class='footer'>Mini Monitor — Projet PSR</div>\n"

"<script>\n"
"var S={cpu:90,mem:85,temp:85,disk:90,net:1000};\n"
"var lastNbAlertes=0;\n"
"var canvases={};\n"

// Fonction son d'alerte
"function playAlert(){\n"
"try{\n"
"var ctx=new(window.AudioContext||"
"window.webkitAudioContext)();\n"
"[880,660,880].forEach(function(f,i){\n"
"var o=ctx.createOscillator();\n"
"var g=ctx.createGain();\n"
"o.connect(g);g.connect(ctx.destination);\n"
"o.frequency.value=f;\n"
"g.gain.setValueAtTime(0.3,ctx.currentTime+i*0.15);\n"
"g.gain.exponentialRampToValueAtTime(\n"
"0.001,ctx.currentTime+i*0.15+0.1);\n"
"o.start(ctx.currentTime+i*0.15);\n"
"o.stop(ctx.currentTime+i*0.15+0.15);\n"
"});}catch(e){}}\n"

// Classe CSS selon valeur
"function cls(v,s){\n"
"if(v>=s)return 'crit';\n"
"if(v>=s*0.75)return 'warn';\n"
"return 'ok';}\n"

// Générer une métrique avec barre
"function metric(icon,label,v,s,unit){\n"
"if(v<=0)return '';\n"
"var c=cls(v,s);\n"
"var w=Math.min(v/s*100,100).toFixed(1);\n"
"var warn=v>=s?' ⚠️':'';\n"
"return '<div class=\"metric\">'"
"+'<div class=\"mh\">'"
"+'<span>'+icon+' '+label+'</span>'"
"+'<span class=\"mv v-'+c+'\">'+v+unit+warn+'</span>'"
"+'</div>'"
"+'<div class=\"bar-bg\">'"
"+'<div class=\"bar b-'+c+'\" style=\"width:'+w+'%%\">'"
"+'</div></div></div>';}\n"

// Dessiner graphique historique sur canvas
"function drawChart(canvasId,data,seuil,color){\n"
"var canvas=document.getElementById(canvasId);\n"
"if(!canvas)return;\n"
"var ctx=canvas.getContext('2d');\n"
"var W=canvas.width=canvas.offsetWidth||200;\n"
"var H=canvas.height=60;\n"
"ctx.clearRect(0,0,W,H);\n"
// Fond grille
"ctx.strokeStyle='#1a1d2e';\n"
"ctx.lineWidth=1;\n"
"for(var y=0;y<=4;y++){\n"
"ctx.beginPath();\n"
"ctx.moveTo(0,y*H/4);\n"
"ctx.lineTo(W,y*H/4);\n"
"ctx.stroke();}\n"
// Ligne seuil
"ctx.strokeStyle='rgba(255,68,68,0.4)';\n"
"ctx.setLineDash([4,4]);\n"
"var sy=H-(seuil/100)*H;\n"
"ctx.beginPath();ctx.moveTo(0,sy);\n"
"ctx.lineTo(W,sy);ctx.stroke();\n"
"ctx.setLineDash([]);\n"
// Courbe données
"var pts=data.filter(function(v){return v>0;});\n"
"if(pts.length<2)return;\n"
"var grad=ctx.createLinearGradient(0,0,W,0);\n"
"grad.addColorStop(0,'rgba(0,212,255,0.3)');\n"
"grad.addColorStop(1,color);\n"
"ctx.strokeStyle=grad;\n"
"ctx.lineWidth=2;\n"
"ctx.beginPath();\n"
"var step=W/(data.length-1);\n"
"data.forEach(function(v,i){\n"
"var x=i*step;\n"
"var y=H-(v/100)*H;\n"
"if(i===0)ctx.moveTo(x,y);\n"
"else ctx.lineTo(x,y);});\n"
"ctx.stroke();\n"
// Zone remplie
"ctx.lineTo(W,H);ctx.lineTo(0,H);\n"
"ctx.closePath();\n"
"ctx.fillStyle='rgba(0,212,255,0.05)';\n"
"ctx.fill();}\n"

// Render principal
"function render(data){\n"
"var g=document.getElementById('grid');\n"
"var h='';\n"
"var online=0,cpuMax=0,tempMax=0;\n"

"for(var i=0;i<data.agents.length;i++){\n"
"var a=data.agents[i];\n"
"var dot,st;\n"
"if(!a.connecte){dot='offline';st='Hors ligne';}\n"
"else if(!a.actif){dot='inactive';st='Inactif';}\n"
"else{dot='online';st='En ligne';online++;\n"
"if(a.cpu>cpuMax)cpuMax=a.cpu;\n"
"if(a.temp>tempMax)tempMax=a.temp;}\n"

"h+='<div class=\"card\">';\n"
"h+='<h2><span class=\"dot '+dot+'\"></span>'"
"+'Agent '+a.id+' — '+st+'</h2>';\n"

"if(a.connecte&&a.actif){\n"
"h+=metric('⚡','CPU',a.cpu,S.cpu,'%%');\n"
"h+=metric('💾','Memoire',a.mem,S.mem,'%%');\n"
"h+=metric('🌡️','Temperature',a.temp,S.temp,' C');\n"
"h+=metric('💿','Disque',a.disk,S.disk,'%%');\n"
"h+=metric('🌐','Reseau',a.network,S.net,' KB/s');\n"
// Canvas pour graphique
"h+='<div class=\"chart-box\">';\n"
"h+='<div class=\"chart-title\">📈 CPU Historique (30s)</div>';\n"
"h+='<canvas id=\"chart-'+a.id+'\"></canvas>';\n"
"h+='</div>';\n"
"h+='<div class=\"maj\">🕐 MAJ: '+a.last_update+'</div>';\n"
"} else {\n"
"h+='<div class=\"no-data\">⚫ Aucune donnee</div>';}\n"
"h+='</div>';}\n"
"g.innerHTML=h;\n"

// Dessiner les graphiques après rendu HTML
"for(var i=0;i<data.agents.length;i++){\n"
"var a=data.agents[i];\n"
"if(a.connecte&&a.actif&&a.hist_cpu){\n"
"drawChart('chart-'+a.id,\n"
"a.hist_cpu,S.cpu,'#00d4ff');}}\n"

// Stats globales
"document.getElementById('s-online')"
".textContent=online;\n"
"document.getElementById('s-cpu')"
".textContent=cpuMax.toFixed(1)+'%%';\n"
"document.getElementById('s-temp')"
".textContent=tempMax.toFixed(1)+'°C';\n"
"document.getElementById('s-alertes')"
".textContent=data.nb_alertes;\n"
"document.getElementById('nb-online')"
".textContent=online;\n"
"document.getElementById('nb-al')"
".textContent=data.nb_alertes;\n"
"document.getElementById('badge')"
".textContent=data.nb_alertes;\n"

// Son si nouvelle alerte
"if(data.nb_alertes>lastNbAlertes){\n"
"playAlert();\n"
"lastNbAlertes=data.nb_alertes;}\n"

// Alertes
"var al=document.getElementById('alertes');\n"
"if(!data.alertes||data.alertes.length===0){\n"
"al.innerHTML='<div class=\"ok-msg\">"
"✅ Systeme nominal</div>';}\n"
"else{\n"
"var ah='';\n"
"var list=data.alertes.slice().reverse();\n"
"for(var j=0;j<list.length;j++){\n"
"var x=list[j];\n"
"ah+='<div class=\"alerte-item\">';\n"
"ah+='<span class=\"ts\">['+x.timestamp+']</span>';\n"
"ah+='<span class=\"ag\">Agent '+x.agent_id+'</span>';\n"
"ah+=x.message+'</div>';}\n"
"al.innerHTML=ah;}\n"

// Heure
"var n=new Date();\n"
"document.getElementById('heure')"
".textContent='🕐 '+n.toLocaleTimeString();}\n"

"function load(){\n"
"fetch('/data')\n"
".then(function(r){return r.json();})\n"
".then(function(d){render(d);})\n"
".catch(function(e){console.error(e);});}\n"

"var c=2;\n"
"function tick(){\n"
"document.getElementById('cnt').textContent=c;\n"
"c--;if(c<0)c=2;}\n"

"load();\n"
"setInterval(load,2000);\n"
"setInterval(tick,1000);\n"
"</script></body></html>\n"
    );
}
// ─── Traiter une requête HTTP ─────────────────────────────
void traiter_requete(int client_fd) {
    char requete[2048];
    memset(requete, 0, sizeof(requete));

    int n = recv(client_fd, requete,
                 sizeof(requete) - 1, 0);
    if (n <= 0) {
        close(client_fd);
        return;
    }

    printf("[WEB] Requête: %.50s\n", requete);

    // ── Augmenter les tailles ici ──────────────────
    char* corps    = malloc(131072);  // 128KB
    char* reponse  = malloc(262144);  // 256KB
    char  content_type[64];

    if (!corps || !reponse) {
        if (corps)   free(corps);
        if (reponse) free(reponse);
        close(client_fd);
        return;
    }

    memset(corps,   0, 131072);
    memset(reponse, 0, 262144);

    // Route /data → JSON
    if (strstr(requete, "GET /data") != NULL) {
        generer_json(corps, 131072);
        strcpy(content_type, "application/json");
        printf("[WEB] JSON envoyé (%zu bytes)\n",
               strlen(corps));

    // Route / → HTML
    } else {
        generer_html(corps, 131072);
        strcpy(content_type,
               "text/html; charset=utf-8");
        printf("[WEB] HTML envoyé (%zu bytes)\n",
               strlen(corps));
    }

    // Construire réponse HTTP
    snprintf(reponse, 262144,
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Cache-Control: no-cache\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        content_type,
        strlen(corps),
        corps);

    send(client_fd, reponse, strlen(reponse), 0);

    // Libérer la mémoire
    free(corps);
    free(reponse);
    close(client_fd);
}
// ─── Thread principal Web ─────────────────────────────────
void* thread_web_func(void* arg) {
    printf("[WEB] ✅ Thread démarré — port %d\n", PORT_WEB);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("[WEB] ❌ Erreur socket");
        pthread_exit(NULL);
    }

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family      = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port        = htons(PORT_WEB);

    if (bind(sockfd, (struct sockaddr*)&servaddr,
             sizeof(servaddr)) < 0) {
        perror("[WEB] ❌ Erreur bind");
        close(sockfd);
        pthread_exit(NULL);
    }

    listen(sockfd, 10);
    printf("[WEB] ✅ Dashboard → http://localhost:%d\n",
           PORT_WEB);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(sockfd,
                              (struct sockaddr*)&client_addr,
                              &client_len);
        if (client_fd < 0) continue;
        traiter_requete(client_fd);
    }

    close(sockfd);
    pthread_exit(NULL);
}
