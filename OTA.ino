WebServer server(80);

/* OTA Upload Page */
const char* uploadPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32 OTA</title>
</head>
<body>
  <h2>ESP32 OTA Update</h2>
  <a href="/log.html" class="button">Open log</a>

  <form method="POST" action="/update" enctype="multipart/form-data">
    <input type="file" name="update">
    <input type="submit" value="Update">
  </form>
</body>
</html>
)rawliteral";


void init_OTA(){
  /* Start WiFi Hotspot */
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);

  Serial.println("ESP32 Hotspot Started");
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP());

  /* Web routes */
  autoupdate_log();

  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", uploadPage);
  });

  server.on("/log", HTTP_GET, []() {
    server.send(200, "text/plain", Log.get());
  });

  server.on("/log/clear", HTTP_GET, []() {
    Log.clear();
    server.send(200, "text/plain", "Log cleared");
  });

  Log.println("Web logger ready");

  server.on("/update", HTTP_POST,
    []() {
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain", Update.hasError() ? "FAIL" : "OK");
      delay(1000);
      ESP.restart();
    },
    []() {
      HTTPUpload& upload = server.upload();

      if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("Update: %s\n", upload.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
          Update.printError(Serial);
        }
      } 
      else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
          Update.printError(Serial);
        }
      } 
      else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
          Serial.printf("Update Success: %u bytes\n", upload.totalSize);
        } else {
          Update.printError(Serial);
        }
      }
    }
  );

  server.begin();
  Serial.println("OTA Web Server started");

  
  xTaskCreatePinnedToCore(
    handle_OTA,
    "WebServer",
    4096,
    nullptr,
    1,
    nullptr,
    1        // pin to core 1
  );
}

void handle_OTA(void *pvParameters){
  for (;;) {
    server.handleClient();
    vTaskDelay(pdMS_TO_TICKS(5));  // yield to WiFi stack
  }
}

void autoupdate_log(){
  server.on("/log.html", HTTP_GET, []() {
  server.send(200, "text/html",
    R"rawliteral(
    <!DOCTYPE html>
    <html>
    <head>
      <title>ESP32 Logs</title>
      <style>
        body { font-family: monospace; white-space: pre; }
        #log { border: 1px solid #ccc; padding: 10px; height: 400px; overflow-y: scroll; background: #f0f0f0; }
      </style>
    </head>
    <body>
      <h2>ESP32 Logs</h2>
      <button onclick="fetch('/log/clear')">Clear Log</button>
      <a href="/" class="button">Open OTA</a>
      <div id="log">Loading...</div>
      <script>
        async function updateLog() {
          try {
            const resp = await fetch('/log');
            const text = await resp.text();
            const logDiv = document.getElementById('log');
            logDiv.textContent = text;
            logDiv.scrollTop = logDiv.scrollHeight; // auto scroll
          } catch(e) {
            console.error(e);
          }
        }

        setInterval(updateLog, 1000); // update every 1 second
        updateLog();
      </script>
    </body>
    </html>
        )rawliteral"
      );
    });
}