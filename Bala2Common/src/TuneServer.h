#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <math.h>
#include "TunePage.h" 

// One tunable number: a slider on the web page bound to a live variable.
struct TuneParam {
  const char* name;
  float* value;                   
  float min, max, step;
};

class TunePanel {
  public:
    virtual ~TunePanel() { }
    virtual void onParamChanged(int index) { }
    virtual void onAction(int index) { }

    static constexpr int MAX_PARAMS = 8, MAX_SERIES = 6, MAX_ACTIONS = 6;

  protected:
    void setTitle(const char* name) { title_ = name; }

    bool addParam(const char *name, float* value, float min, float max, float step) {
      if (nParams_ >= MAX_PARAMS) return false;
      params_[nParams_++] = {name, value, min, max, step};
      return true;
    }

    bool addSeries(const char* name) {
      if (nSeries_ >= MAX_SERIES) return false;
      series_[nSeries_++] = name;
      return true;
    }

    bool addAction(const char *name) {           // one button
      if (nActions_ >= MAX_ACTIONS) return false;
      actions_[nActions_++] = name;
      return true;

    }
    void setChart(float yMin, float yMax, const char *unit) { yMin_ = yMin; yMax_ = yMax; unit_ = unit; }
    void setHighlight(int seriesIndex) { highlight_ = seriesIndex; }  

    private:
      friend class TuneServer; 
      const char *title_ = "BALA2";
      TuneParam   params_[MAX_PARAMS];
      int         nParams_ = 0;
      const char *series_[MAX_SERIES];
      int         nSeries_ = 0;
      const char *actions_[MAX_ACTIONS];
      int         nActions_ = 0;
      float       yMin_ = -90, yMax_ = 90;
      const char *unit_ = "";
      int         highlight_ = -1;
};

class TuneServer {
  public:
    explicit TuneServer(TunePanel &panel, uint16_t port = 80) : panel_(panel), server_(port) {}

    bool begin(const char *ssid, const char *pass, const char *apName, const char *apPass,
              const char *hostname = "bala2", uint32_t timeoutMs = 10000) {
      WiFi.setHostname(hostname);
      WiFi.mode(WIFI_STA);
      if (ssid && *ssid) {
        WiFi.begin(ssid, pass);
        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) delay(100);
      }
      if (WiFi.status() == WL_CONNECTED) {
        apMode_ = false;
        WiFi.setSleep(false);             // Wi-Fi power saving adds ~100 ms of lag
        address_ = WiFi.localIP().toString();
      } else {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_AP);
        WiFi.softAP(apName, apPass);      // apPass must be at least 8 characters
        apMode_ = true;
        address_ = WiFi.softAPIP().toString();
      }
      if (MDNS.begin(hostname)) MDNS.addService("http", "tcp", 80);

      server_.on("/",       HTTP_GET, [this] { server_.send_P(200, "text/html", TUNE_PAGE); });
      server_.on("/config", HTTP_GET, [this] { handleConfig(); });
      server_.on("/set",    HTTP_GET, [this] { handleSet(); });
      server_.on("/action", HTTP_GET, [this] { handleAction(); });
      server_.on("/data",   HTTP_GET, [this] { handleData(); });
      server_.onNotFound([this] { server_.send(404, "text/plain", "not found"); });
      server_.begin();
      return !apMode_;
    }

    void handle() { server_.handleClient(); }     // call every pass of loop()

    // Add one chart row: one value per series, in the order they were added.
    void push(uint32_t tMs, const float *values) {
      seq_++;
      Row &r = rows_[seq_ % CAPACITY];
      r.t = tMs;
      for (int k = 0; k < panel_.nSeries_; k++) r.v[k] = values[k];
    }

    const String &address() const { return address_; }
    bool apMode() const { return apMode_; }

    // Development only: let pages opened from your computer (tune_page.html?robot=...) call the robot.
    // While on, any web page open in your browser could also change parameters on the robot.
    void allowCrossOrigin(bool on) { cors_ = on; }

  private:
    static constexpr uint32_t CAPACITY = 500;          // 5 s of history at 100 Hz
    static constexpr uint32_t MAX_ROWS_PER_REPLY = 200;

    struct Row { uint32_t t; float v[TunePanel::MAX_SERIES]; };

    TunePanel &panel_;
    WebServer  server_;
    Row        rows_[CAPACITY];
    uint32_t   seq_ = 0;                                // number of the newest row
    String     address_;
    bool       apMode_ = false;
    bool       cors_ = false;

    void reply(int code, const char *type, const String &body) {
      if (cors_) server_.sendHeader("Access-Control-Allow-Origin", "*");
      server_.send(code, type, body);
    }

    // {"title":..,"unit":..,"yMin":..,"yMax":..,"highlight":..,"params":[..],"series":[..],"actions":[..]}
    void handleConfig() {
      String j;
      j.reserve(768);
      j += "{\"title\":\"";  j += panel_.title_;
      j += "\",\"unit\":\""; j += panel_.unit_;
      j += "\",\"yMin\":";   j += String(panel_.yMin_, 2);
      j += ",\"yMax\":";     j += String(panel_.yMax_, 2);
      j += ",\"highlight\":"; j += panel_.highlight_;
      j += ",\"params\":[";
      for (int i = 0; i < panel_.nParams_; i++) {
        const TuneParam &p = panel_.params_[i];
        if (i) j += ',';
        j += "{\"name\":\""; j += p.name;
        j += "\",\"value\":"; j += String(*p.value, 4);
        j += ",\"min\":";     j += String(p.min, 4);
        j += ",\"max\":";     j += String(p.max, 4);
        j += ",\"step\":";    j += String(p.step, 4);
        j += '}';
      }
      j += "],\"series\":[";
      for (int i = 0; i < panel_.nSeries_; i++) { if (i) j += ','; j += '"'; j += panel_.series_[i]; j += '"'; }
      j += "],\"actions\":[";
      for (int i = 0; i < panel_.nActions_; i++) { if (i) j += ','; j += '"'; j += panel_.actions_[i]; j += '"'; }
      j += "]}";
      reply(200, "application/json", j);
    }

    // /set?name=alpha&value=0.97  -> clamps to [min, max], applies, replies with the value used
    void handleSet() {
      if (!server_.hasArg("name") || !server_.hasArg("value")) {
        reply(400, "text/plain", "need name and value");
        return;
      }
      String name = server_.arg("name");
      float v = server_.arg("value").toFloat();
      for (int i = 0; i < panel_.nParams_; i++) {
        TuneParam &p = panel_.params_[i];
        if (name != p.name) continue;
        if (isnan(v)) { reply(400, "text/plain", "bad value"); return; }
        v = constrain(v, p.min, p.max);
        *p.value = v;                                   // the live variable changes here
        panel_.onParamChanged(i);
        reply(200, "application/json",
              String("{\"name\":\"") + p.name + "\",\"value\":" + String(v, 4) + "}");
        return;
      }
      reply(404, "text/plain", "unknown param");
    }

    // /action?i=0
    void handleAction() {
      int i = server_.hasArg("i") ? server_.arg("i").toInt() : -1;
      if (i < 0 || i >= panel_.nActions_) { reply(400, "text/plain", "bad action"); return; }
      panel_.onAction(i);
      reply(200, "application/json", "{\"ok\":true}");
    }

    // /data?since=N  -> {"seq":M,"rows":[[t,v0,v1,..],...]}  rows N+1..M
    // If the robot rebooted, seq drops below the page's N and the page starts over.
    void handleData() {
      uint32_t since  = server_.hasArg("since") ? strtoul(server_.arg("since").c_str(), nullptr, 10) : 0;
      uint32_t oldest = (seq_ > CAPACITY) ? seq_ - CAPACITY + 1 : 1;
      uint32_t from   = since + 1;
      if (from < oldest) from = oldest;
      uint32_t to = seq_;
      if (from <= to && to - from + 1 > MAX_ROWS_PER_REPLY) to = from + MAX_ROWS_PER_REPLY - 1;

      String j;
      j.reserve(64 + (from <= to ? (to - from + 1) : 0) * (12 + 10 * panel_.nSeries_));
      j += "{\"seq\":"; j += to; j += ",\"rows\":[";
      for (uint32_t s = from; s <= to; s++) {
        const Row &r = rows_[s % CAPACITY];
        if (s != from) j += ',';
        j += '['; j += r.t;
        for (int k = 0; k < panel_.nSeries_; k++) { j += ','; j += String(r.v[k], 3); }
        j += ']';
      }
      j += "]}";
      reply(200, "application/json", j);
    }
};
