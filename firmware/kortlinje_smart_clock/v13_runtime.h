#pragma once

#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <cJSON.h>
#include <math.h>
#include <esp_random.h>
#include "public_ca_roots.h"

// v1.3 application layer. The v1.2.5 VK1640 driver and physical map live in
// the sketch and are deliberately left intact.
enum ConfiguredMode { MODE_AUTO, MODE_CLOCK, MODE_BUS, MODE_WEATHER, MODE_SENSOR, MODE_NIGHT };
enum ActiveScreen { SCREEN_CLOCK, SCREEN_BUS, SCREEN_WEATHER, SCREEN_SENSOR, SCREEN_ANIMATION };
enum ActiveScreenReason { REASON_MANUAL_MODE, REASON_AUTO_COMMUTE,
  REASON_AUTO_DEFAULT, REASON_TIME_NOT_SET, REASON_AUTO_NIGHT, REASON_REMOTE_MODE, REASON_DISPLAY_OFF };

struct ClockConfig {
  ConfiguredMode mode;
  bool commuteEnabled;
  int commuteStartMinute, commuteEndMinute;
  int nightStartMinute, nightEndMinute;
  uint8_t normalBrightness, dimBrightness, lateBrightness;
  ambient::Durations durations;
};
struct RuntimeState {
  ActiveScreen screen;
  ActiveScreenReason reason;
  unsigned long lastScreenChangeMillis;
  uint8_t effectiveBrightness;
};
struct SensorState {
  bool hasReading;
  float temperatureC;
  int humidityPercent;
  unsigned long lastUpdateMillis;
};

struct Arrival {
  char route[8], stop[8], direction, destination[64];
  time_t eta;
  uint16_t traceIndex;
  uint8_t endpointIndex;
};
static constexpr uint8_t BUS_ARRIVALS_PER_ENDPOINT = 3;
struct BusEndpoint {
  char stop[8], route[8];
  const char *label;
  Arrival arrivals[BUS_ARRIVALS_PER_ENDPOINT];
  uint8_t count;
  bool healthy, everSuccess;
  unsigned long lastAttemptMs, lastSuccessMs;
  uint16_t responseRowCount;
};
struct WeatherState {
  bool currentValid, currentApiHealthy, rainValid, rainApiHealthy;
  int hkoIconCode, temperatureC, humidityPercent, rainProbabilityNext2h;
  char temperatureStation[32];
  unsigned long currentLastSuccessMs, rainLastSuccessMs;
};

static ClockConfig v13Config = {};
static RuntimeState v13Runtime = { SCREEN_CLOCK, REASON_TIME_NOT_SET, 0, 7 };
static SensorState sensorState = {};
static WeatherState weatherState = {};
// Public edition starts with no configured routes.
static BusEndpoint busEndpoints[3] = {};
static constexpr size_t BUS_ENDPOINT_COUNT = sizeof(busEndpoints)/sizeof(busEndpoints[0]);
static uint8_t busEndpointCount=0;
static constexpr size_t BUS_CANDIDATE_CAPACITY = BUS_ENDPOINT_COUNT*BUS_ARRIVALS_PER_ENDPOINT;
// Preserve the original maximum of four displayed routes for future expansion.
static constexpr size_t BUS_DISPLAY_CAPACITY = BUS_ENDPOINT_COUNT < 4 ? BUS_ENDPOINT_COUNT : 4;
static_assert(BUS_CANDIDATE_CAPACITY <= UINT8_MAX, "Bus candidate indexes must fit uint8_t");
static Arrival displayArrivals[BUS_DISPLAY_CAPACITY] = {};
static uint8_t displayArrivalCount = 0, busCarouselIndex = 0, weatherCarouselIndex = 0;
static uint8_t busRawArrivalCount = 0, busSelectorArrivalCount = 0;
static uint8_t busSameRouteLaterCount = 0;
static unsigned long busSelectionLastRefreshMs = 0;
static bool busSelectionLockFailed = false;
static unsigned long busCarouselMs = 0, weatherCarouselMs = 0;
static SemaphoreHandle_t v13DataMutex = nullptr;
static TaskHandle_t v13NetworkTaskHandle = nullptr;
// Remote commands are RAM-only. A temporary mode expires to AUTO; saving the
// persistent Display settings or rebooting restores the configured mode.
struct RemoteOverride {
  bool active = false;
  ConfiguredMode mode = MODE_AUTO;
  uint32_t started = 0, duration = 0;
  bool expired(uint32_t now) const {
    return active && duration != 0 && uint32_t(now-started) >= duration;
  }
  ConfiguredMode effective(ConfiguredMode saved, uint32_t now) const {
    return !active ? saved : expired(now) ? MODE_AUTO : mode;
  }
};
static RemoteOverride v14Remote;
static ambient::Cycle v14Cycle;
static ambient::NightCycle v146NightCycle;
static ambient::NightBag v146NightBag;
static ambient::NightPattern v146NightPattern=ambient::NIGHT_WAVE;
static ambient::ShuffleBag v14Bag;
static ambient::Pattern v14Pattern = ambient::WAVE;
static ambient::WeatherMixBag v144Mix;
static bool v144WeatherAnimation=false;
static ambient::WeatherScene v144Scene=ambient::WX_CLOUD;
static bool v14DisplayOff = false;
static bool v14Night = false;
static bool v148LateNight=false;
static bool v14NightIndicator = false;
static int v14BrightnessOverride = -1;
static uint32_t v14LastPatternFrameMs = 0;

static int boundedSeconds(int value,int fallback,int low,int high) {
  return value>=low && value<=high ? value : fallback;
}

static constexpr unsigned long BUS_POLL_MS = 60000UL;
static constexpr unsigned long BUS_FRESH_MS = 120000UL;
static constexpr unsigned long WEATHER_FRESH_MS = 1800000UL;
static constexpr unsigned long SENSOR_VALID_FOR_MS = 600000UL;
static constexpr unsigned long CAROUSEL_MS = 5000UL;
static constexpr int WARMUP_MINUTES = 5;

static bool v13Lock(TickType_t ticks = pdMS_TO_TICKS(30)) {
  return v13DataMutex && xSemaphoreTake(v13DataMutex, ticks) == pdTRUE;
}
static void v13Unlock() { xSemaphoreGive(v13DataMutex); }
static int minuteFromHHMM(const String &s) {
  if (!validTimeString(s)) return -1;
  return s.substring(0,2).toInt() * 60 + s.substring(3,5).toInt();
}
static bool inWindow(int nowMinute, int start, int end) {
  return ambient::inWindow(nowMinute,start,end);
}
static ConfiguredMode parseMode(const String &s) {
  if (s == "CLOCK") return MODE_CLOCK;
  if (s == "BUS") return MODE_BUS;
  if (s == "WEATHER") return MODE_WEATHER;
  if (s == "SENSOR") return MODE_SENSOR;
  if (s == "NIGHT") return MODE_NIGHT;
  return MODE_AUTO;
}
static const char *modeName(ConfiguredMode m) {
  switch (m) { case MODE_CLOCK: return "CLOCK"; case MODE_BUS: return "BUS";
    case MODE_WEATHER: return "WEATHER"; case MODE_SENSOR: return "SENSOR";
    case MODE_NIGHT: return "NIGHT";
    default: return "AUTO"; }
}
static const char *screenName(ActiveScreen s) {
  switch(s) { case SCREEN_BUS: return "BUS"; case SCREEN_WEATHER: return "WEATHER";
    case SCREEN_SENSOR: return "SENSOR"; case SCREEN_ANIMATION: return "ANIMATION";
    default: return "CLOCK"; }
}
static const char *reasonName(ActiveScreenReason r) {
  switch(r) { case REASON_MANUAL_MODE: return "manual_mode";
    case REASON_AUTO_COMMUTE: return "auto_commute";
    case REASON_AUTO_DEFAULT: return "auto_default";
    case REASON_AUTO_NIGHT: return "auto_night";
    case REASON_REMOTE_MODE: return "remote_mode";
    case REASON_DISPLAY_OFF: return "display_off";
    default: return "time_not_set"; }
}
// Route/stop configuration is applied at boot before the worker starts.
// One NVS string is committed atomically; a save triggers an ESP32 restart
// rather than changing mutable endpoints during an in-flight HTTPS request.
struct BusRouteEntry { char route[8], stop[8]; };
static constexpr char DEFAULT_BUS_CONFIG[]="-"; // explicit zero-route sentinel
static bool normalizeBusEntry(String route,String stop,BusRouteEntry &out) {
  route.trim(); route.toUpperCase(); stop.trim();
  if(!route.length() || route.length()>5 || stop.length()!=6) return false;
  bool digit=false;
  for(unsigned i=0;i<route.length();++i) {
    char c=route[i];
    if(c>='0' && c<='9') digit=true;
    else if(c<'A' || c>'Z') return false;
  }
  if(!digit) return false;
  for(unsigned i=0;i<stop.length();++i) if(stop[i]<'0' || stop[i]>'9') return false;
  strlcpy(out.route,route.c_str(),sizeof(out.route));
  strlcpy(out.stop,stop.c_str(),sizeof(out.stop)); return true;
}
static bool parseBusConfig(const String &raw,BusRouteEntry *out,uint8_t &count) {
  count=0;
  if(raw=="-" || !raw.length())return true;
  if(raw.length()>64) return false;
  unsigned start=0;
  while(start<raw.length()) {
    unsigned end=start,comma=start;
    while(end<raw.length() && raw[end]!=';') ++end;
    while(comma<end && raw[comma]!=',') ++comma;
    if(count>=BUS_ENDPOINT_COUNT || comma==start || comma==end ||
        !normalizeBusEntry(raw.substring(start,comma),raw.substring(comma+1,end),out[count])) return false;
    for(uint8_t j=0;j<count;++j) if(!strcmp(out[j].route,out[count].route)) return false;
    ++count;
    if(end==raw.length()) return true;
    start=end+1;
  }
  return false;
}
static void loadBusRoutesAtBoot() {
  BusRouteEntry entries[BUS_ENDPOINT_COUNT]={}; uint8_t count=0;
  preferences.begin("kortcfg",true);
  String raw=preferences.getString("busfeeds",DEFAULT_BUS_CONFIG);
  preferences.end();
  if(!parseBusConfig(raw,entries,count)) parseBusConfig(DEFAULT_BUS_CONFIG,entries,count);
  busEndpointCount=count;
  for(uint8_t i=0;i<BUS_ENDPOINT_COUNT;++i) {
    busEndpoints[i]=BusEndpoint{};
    if(i>=count) continue;
    strlcpy(busEndpoints[i].route,entries[i].route,sizeof(busEndpoints[i].route));
    strlcpy(busEndpoints[i].stop,entries[i].stop,sizeof(busEndpoints[i].stop));
    busEndpoints[i].label="Configured stop";
  }
  displayArrivalCount=busCarouselIndex=busRawArrivalCount=busSelectorArrivalCount=busSameRouteLaterCount=0;
}
static void loadV13Config() {
  ClockConfig next={};
  next.mode = parseMode(displayMode);
  next.commuteEnabled = morningBusEnabled && busEndpointCount>0;
  next.commuteStartMinute = minuteFromHHMM(morningBusStart);
  next.commuteEndMinute = minuteFromHHMM(morningBusEnd);
  if (next.commuteStartMinute < 0) next.commuteStartMinute = 480;
  if (next.commuteEndMinute < 0) next.commuteEndMinute = 600;
  next.normalBrightness = constrain(brightness, 0, 7);
  next.dimBrightness = constrain(nightBrightness, 0, 7);
  next.lateBrightness = constrain(lateNightBrightness,0,7);
  preferences.begin("kortcfg", true);
  String ns = preferences.getString("nightst", "23:00");
  String ne = preferences.getString("nightend", "07:00");
  next.durations.clockSeconds = boundedSeconds(preferences.getUInt("ambclk",120),120,5,3600);
  next.durations.weatherSeconds = boundedSeconds(preferences.getUInt("ambwx",10),10,10,60);
  // User explicitly chose 12 seconds in v1.4.4. Separate key preserves prior
  // v1.4.1-3 values for rollback and persists later user edits.
  next.durations.patternSeconds = boundedSeconds(preferences.getUInt("ambpat2",12),12,3,30);
  preferences.end();
  next.nightStartMinute = minuteFromHHMM(ns);
  next.nightEndMinute = minuteFromHHMM(ne);
  if (next.nightStartMinute < 0) next.nightStartMinute = 1380;
  if (next.nightEndMinute < 0) next.nightEndMinute = 420;
  if (v13DataMutex) xSemaphoreTake(v13DataMutex,portMAX_DELAY);
  v13Config=next;
  if (v13DataMutex) v13Unlock();
  v14Cycle.reset(); v146NightCycle.reset();
}
static void setMockSensorData() {
  sensorState = { true, 24.0f, 61, millis() };
}
static bool sensorReadingValid() {
  return sensorState.hasReading &&
    (unsigned long)(millis() - sensorState.lastUpdateMillis) <= SENSOR_VALID_FOR_MS;
}
static void selectAmbientPattern(uint32_t now) {
  bool usable=false;
  ambient::WeatherScene scene=ambient::WX_CLOUD;
  if (v13Lock()) {
    usable=weatherState.currentValid &&
      uint32_t(now-uint32_t(weatherState.currentLastSuccessMs))<=WEATHER_FRESH_MS &&
      ambient::weatherSceneForHko(weatherState.hkoIconCode,scene);
    v13Unlock();
  }
  v144WeatherAnimation=usable && v144Mix.next([](){return esp_random();});
  if (v144WeatherAnimation) v144Scene=scene;
  else v14Pattern=v14Bag.next([](){return esp_random();});
}
static void updateRuntime() {
  struct tm t;
  const uint32_t now = millis();
  bool clockValid = getLocalTime(&t, 0);
  int minute = clockValid ? t.tm_hour * 60 + t.tm_min : -1;
  // The remote struct is changed on the web server/main loop only; the
  // worker copies it under v13DataMutex when calculating polling eligibility.
  // Normalize expired overrides on the main task so rollover cannot revive
  // a long-expired temporary mode. AUTO remains selected until settings save/reboot.
  if (v14Remote.expired(now) && v13Lock()) {
    v14Remote.mode=MODE_AUTO; v14Remote.duration=0;
    v13Unlock();
  }
  ConfiguredMode mode = v14Remote.effective(v13Config.mode, now);
  bool night = clockValid && inWindow(minute,v13Config.nightStartMinute,v13Config.nightEndMinute);
  // 01:00 is measured within the configured night window, not simply
  // minute>=60 (which would wrongly dim the evening before midnight).
  int cutOffset=(60-v13Config.nightStartMinute+1440)%1440;
  int nightLength=(v13Config.nightEndMinute-v13Config.nightStartMinute+1440)%1440;
  int nightElapsed=(minute-v13Config.nightStartMinute+1440)%1440;
  bool late=night && (cutOffset<nightLength ? nightElapsed>=cutOffset :
    (v13Config.nightStartMinute>=60 && v13Config.nightStartMinute<720));
  if ((night && !v14Night) || (late && !v148LateNight)) v14BrightnessOverride=-1;
  v14Night=night; v148LateNight=late;
  v14NightIndicator=night || mode==MODE_NIGHT;
  bool commute = clockValid && v13Config.commuteEnabled &&
    inWindow(minute,v13Config.commuteStartMinute,v13Config.commuteEndMinute);
  // Night wins a schedule overlap; manual remote modes can still be used,
  // but remain at the scheduled night brightness unless explicitly adjusted.
  bool eligible = mode==MODE_AUTO && clockValid && !night && !commute && !v14DisplayOff;
  bool newStage = v14Cycle.update(eligible,now,v13Config.durations);
  if (newStage && v14Cycle.stage==ambient::PATTERN)
    selectAmbientPattern(now);
  // Night Mode is either the scheduled Auto window or explicit Night mode.
  // It uses clock + a calm animation, no weather information. Preserve
  // scheduled-night precedence over commute and existing manual overrides.
  bool nightEligible=clockValid && !v14DisplayOff &&
    ((mode==MODE_AUTO && night) || mode==MODE_NIGHT);
  bool newNightStage=v146NightCycle.update(nightEligible,now);
  if(newNightStage && v146NightCycle.pattern)
    v146NightPattern=v146NightBag.next([](){return esp_random();});
  bool nightAnimation=v146NightCycle.active && v146NightCycle.pattern;
  ActiveScreen next=SCREEN_CLOCK;
  ActiveScreenReason why=REASON_TIME_NOT_SET;
  if (mode!=MODE_AUTO) {
    why=v14Remote.active ? REASON_REMOTE_MODE : REASON_MANUAL_MODE;
    switch(mode) {
      case MODE_BUS: next=SCREEN_BUS; break;
      case MODE_WEATHER: next=SCREEN_WEATHER; break;
      case MODE_SENSOR: next=SCREEN_SENSOR; break;
      case MODE_NIGHT: if(nightAnimation) next=SCREEN_ANIMATION; break;
      default: break;
    }
  } else if (clockValid) {
    if (night) { why=REASON_AUTO_NIGHT; if(nightAnimation) next=SCREEN_ANIMATION; }
    else if (commute) { next=SCREEN_BUS; why=REASON_AUTO_COMMUTE; }
    else {
      why=REASON_AUTO_DEFAULT;
      if (eligible && v14Cycle.stage==ambient::WEATHER) next=SCREEN_WEATHER;
      else if (eligible && v14Cycle.stage==ambient::PATTERN) next=SCREEN_ANIMATION;
    }
  }
  if (next!=v13Runtime.screen) {
    v13Runtime.screen=next;
    v13Runtime.lastScreenChangeMillis=now;
    busCarouselMs=weatherCarouselMs=now;
    if (next==SCREEN_WEATHER) weatherCarouselIndex=0;
  }
  if (newStage && next==SCREEN_WEATHER) {
    weatherCarouselIndex=0; weatherCarouselMs=now;
  }
  v13Runtime.reason=v14DisplayOff ? REASON_DISPLAY_OFF : why;
  int level=v14BrightnessOverride>=0 ? v14BrightnessOverride :
    v14NightIndicator ? (v148LateNight?v13Config.lateBrightness:v13Config.dimBrightness) : v13Config.normalBrightness;
  // Animations follow the same scheduled or temporary brightness as the clock.
  v13Runtime.effectiveBrightness=constrain(level,0,7);
}
static bool busShouldPoll() {
  if (!busEndpointCount || WiFi.status()!=WL_CONNECTED || firmwareUpdateInProgress) return false;
  if (time(nullptr)<1700000000) return false;
  if (!v13Lock()) return false;
  ClockConfig cfg=v13Config;
  RemoteOverride remote=v14Remote;
  v13Unlock();
  ConfiguredMode mode=remote.effective(cfg.mode,millis());
  if (mode==MODE_BUS) return true;
  if (mode!=MODE_AUTO || !cfg.commuteEnabled) return false;
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;
  int minute = t.tm_hour*60+t.tm_min;
  // Retain the original 5-minute warm-up even when the last minutes of the
  // scheduled night overlap it. A commute starting during night may prefetch.
  int warmStart = (cfg.commuteStartMinute-WARMUP_MINUTES+1440)%1440;
  return cfg.commuteStartMinute!=cfg.commuteEndMinute &&
    inWindow(minute,warmStart,cfg.commuteEndMinute);
}
static const char *jsonString(const cJSON *obj, const char *key) {
  const cJSON *v = cJSON_GetObjectItemCaseSensitive(obj,key);
  return cJSON_IsString(v) && v->valuestring ? v->valuestring : "";
}
static bool parseIsoEpoch(const char *s, time_t *out) {
  if (!s || strlen(s)<19) return false;
  int y,mo,d,h,mi,se;
  if (sscanf(s,"%4d-%2d-%2dT%2d:%2d:%2d",&y,&mo,&d,&h,&mi,&se)!=6) return false;
  if (y<2020 || mo<1 || mo>12 || d<1 || d>31 || h>23 || mi>59 || se>60) return false;
  struct tm t={}; t.tm_year=y-1900; t.tm_mon=mo-1; t.tm_mday=d;
  t.tm_hour=h; t.tm_min=mi; t.tm_sec=se; t.tm_isdst=-1;
  // ESP32 time zone is set to HKT-8 by the proven v1.2.5 NTP setup.
  *out=mktime(&t);
  return *out>0;
}
static bool fetchJson(const String &url, cJSON **root) {
  *root=nullptr;
  WiFiClientSecure client;
  // Fail closed until NTP and certificate validation are available.
  if(time(nullptr)<1700000000)return false;
  client.setCACert(PUBLIC_API_CA_ROOTS);
  client.setTimeout(3000);
  HTTPClient http;
  http.setTimeout(3000);
  http.setConnectTimeout(3000);
  if (!http.begin(client,url)) return false;
  int code=http.GET();
  if (code==200) {
    String body=http.getString();
    if (body.length()<30000) *root=cJSON_Parse(body.c_str());
  }
  http.end();
  return *root!=nullptr;
}
static bool pollBusEndpoint(uint8_t i) {
  if (i>=busEndpointCount) return false;
  BusEndpoint &ep=busEndpoints[i];
  String url="https://rt.data.gov.hk/v2/transport/citybus/eta/CTB/";
  url+=ep.stop; url+="/"; url+=ep.route;
  cJSON *root=nullptr;
  if (!fetchJson(url,&root)) return false;
  const cJSON *data=cJSON_GetObjectItemCaseSensitive(root,"data");
  if (!cJSON_IsArray(data)) { cJSON_Delete(root); return false; }
  int rowCount=cJSON_GetArraySize(data);
  Arrival parsed[BUS_ARRIVALS_PER_ENDPOINT]={}; uint8_t count=0;
  for (const cJSON *row=data->child; row; row=row->next) {
    const char *route=jsonString(row,"route"), *stop=jsonString(row,"stop"), *eta=jsonString(row,"eta");
    time_t when=0;
    bool valid=eta[0] && parseIsoEpoch(eta,&when);
    if (strcmp(route,ep.route) || strcmp(stop,ep.stop) || !valid || count>=BUS_ARRIVALS_PER_ENDPOINT) continue;
    Arrival &a=parsed[count++];
    strlcpy(a.route,ep.route,sizeof(a.route));
    strlcpy(a.stop,ep.stop,sizeof(a.stop));
    a.direction=jsonString(row,"dir")[0];
    strlcpy(a.destination,jsonString(row,"dest_en"),sizeof(a.destination));
    a.eta=when;
    a.endpointIndex=i;
  }
  cJSON_Delete(root);
  if (!v13Lock(pdMS_TO_TICKS(200))) return false;
  ep.responseRowCount=rowCount>UINT16_MAX ? UINT16_MAX : rowCount;
  memcpy(ep.arrivals,parsed,sizeof(parsed)); ep.count=count;
  ep.healthy=true; ep.everSuccess=true; ep.lastSuccessMs=millis();
  v13Unlock();
  return true;
}

static bool pollHko() {
  cJSON *root=nullptr;
  if (!fetchJson("https://data.weather.gov.hk/weatherAPI/opendata/weather.php?dataType=rhrread&lang=en",&root)) return false;
  const cJSON *temps=cJSON_GetObjectItemCaseSensitive(
    cJSON_GetObjectItemCaseSensitive(root,"temperature"),"data");
  const cJSON *icons=cJSON_GetObjectItemCaseSensitive(root,"icon");
  const cJSON *humidity=cJSON_GetObjectItemCaseSensitive(
    cJSON_GetObjectItemCaseSensitive(root,"humidity"),"data");
  bool found=false; int temp=0;
  char station[32]="";
  for (const cJSON *row=cJSON_IsArray(temps)?temps->child:nullptr; row; row=row->next) {
    const cJSON *value=cJSON_GetObjectItemCaseSensitive(row,"value");
    if (!cJSON_IsNumber(value)) continue;
    const char *place=jsonString(row,"place");
    if (!strcmp(place,"Hong Kong Observatory")) {
      found=true; temp=value->valueint; strlcpy(station,place,sizeof(station)); break;
    }
  }
  const cJSON *icon=cJSON_IsArray(icons)?icons->child:nullptr;
  const cJSON *rhrow=cJSON_IsArray(humidity)?humidity->child:nullptr;
  const cJSON *rh=rhrow?cJSON_GetObjectItemCaseSensitive(rhrow,"value"):nullptr;
  if (!found || !cJSON_IsNumber(icon)) { cJSON_Delete(root); return false; }
  if (!v13Lock(pdMS_TO_TICKS(200))) { cJSON_Delete(root); return false; }
  weatherState.currentValid=true; weatherState.currentApiHealthy=true;
  weatherState.temperatureC=temp; weatherState.hkoIconCode=icon->valueint;
  weatherState.humidityPercent=cJSON_IsNumber(rh)?rh->valueint:-1;
  strlcpy(weatherState.temperatureStation,station,sizeof(weatherState.temperatureStation));
  weatherState.currentLastSuccessMs=millis(); v13Unlock();
  cJSON_Delete(root); return true;
}
static bool pollRain() {
  // Open-Meteo timestamps mark the END of each preceding-hour bucket.
  cJSON *root=nullptr;
  const String url="https://api.open-meteo.com/v1/forecast?latitude=22.302&longitude=114.174&hourly=precipitation_probability&past_hours=1&forecast_hours=5&timeformat=unixtime&timezone=Asia%2FHong_Kong";
  if (!fetchJson(url,&root)) return false;
  const cJSON *hourly=cJSON_GetObjectItemCaseSensitive(root,"hourly");
  const cJSON *times=cJSON_GetObjectItemCaseSensitive(hourly,"time");
  const cJSON *probs=cJSON_GetObjectItemCaseSensitive(hourly,"precipitation_probability");
  if (!cJSON_IsArray(times) || !cJSON_IsArray(probs)) { cJSON_Delete(root); return false; }
  time_t now=time(nullptr); int best=-1;
  const cJSON *t=times->child, *p=probs->child;
  for (; t && p; t=t->next,p=p->next) {
    if (!cJSON_IsNumber(t) || !cJSON_IsNumber(p)) continue;
    time_t end=(time_t)t->valuedouble, start=end-3600;
    if (start < now+7200 && end > now) best=max(best,constrain(p->valueint,0,100));
  }
  cJSON_Delete(root);
  if (best<0) return false;
  if (!v13Lock(pdMS_TO_TICKS(200))) return false;
  weatherState.rainValid=true; weatherState.rainApiHealthy=true;
  weatherState.rainProbabilityNext2h=best; weatherState.rainLastSuccessMs=millis();
  v13Unlock(); return true;
}
static void networkWorker(void *) {
  const unsigned long boot=millis();
  unsigned long hkoAttempt=0,rainAttempt=0;
  bool hkoTried=false,rainTried=false;
  while (true) {
    if (WiFi.status()==WL_CONNECTED && !firmwareUpdateInProgress) {
      if (busShouldPoll()) {
        for (uint8_t i=0;i<busEndpointCount;i++) {
          BusEndpoint &ep=busEndpoints[i];
          unsigned long now=millis();
          if (now-boot<i*10000UL || (ep.lastAttemptMs && now-ep.lastAttemptMs<BUS_POLL_MS)) continue;
          if (!v13Lock()) continue;
          ep.lastAttemptMs=now;
          v13Unlock();
          bool ok=pollBusEndpoint(i);
          if (!ok && v13Lock()) { ep.healthy=false; v13Unlock(); }
          break; // one endpoint per worker pass
        }
      }
      unsigned long now=millis();
      if (now-boot>=5000 && (!hkoTried || now-hkoAttempt>=300000UL)) {
        hkoTried=true; hkoAttempt=now;
        if (!pollHko() && v13Lock()) { weatherState.currentApiHealthy=false; v13Unlock(); }
      }
      now=millis();
      if (now-boot>=15000 && time(nullptr)>1700000000 &&
          (!rainTried || now-rainAttempt>=900000UL)) {
        rainTried=true; rainAttempt=now;
        if (!pollRain() && v13Lock()) { weatherState.rainApiHealthy=false; v13Unlock(); }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}
static void startV13Network() {
  if (!v13DataMutex) v13DataMutex=xSemaphoreCreateMutex();
  if (v13DataMutex && !v13NetworkTaskHandle)
    xTaskCreatePinnedToCore(networkWorker,"clock-data",12288,nullptr,1,&v13NetworkTaskHandle,0);
}

static bool sameArrival(const Arrival &a,const Arrival &b,int tolerance=60) {
  return !strcmp(a.route,b.route) && a.direction==b.direction &&
    !strcmp(a.destination,b.destination) && labs((long)(a.eta-b.eta))<=tolerance;
}
static bool freshEndpoint(const BusEndpoint &ep, unsigned long nowMs) {
  return ep.everSuccess && (unsigned long)(nowMs-ep.lastSuccessMs)<=BUS_FRESH_MS;
}
static void refreshBusList() {
  Arrival prior={}; bool hadPrior=false;
  if (busCarouselIndex<displayArrivalCount) { prior=displayArrivals[busCarouselIndex]; hadPrior=true; }
  Arrival priorList[BUS_DISPLAY_CAPACITY]={}; uint8_t priorCount=displayArrivalCount;
  memcpy(priorList,displayArrivals,priorCount*sizeof(Arrival));
  Arrival candidates[BUS_CANDIDATE_CAPACITY]={}; uint8_t n=0;
  unsigned long nowMs=millis(); time_t now=time(nullptr);
  if (now<1700000000) {
    displayArrivalCount=0; busCarouselIndex=0; busRawArrivalCount=0;
    busSelectorArrivalCount=0; busSameRouteLaterCount=0;
    busSelectionLastRefreshMs=nowMs;
    busSelectionLockFailed=false; return;
  }
  bool selectedLock=v13Lock();
  busSelectionLockFailed=!selectedLock;
  if (selectedLock) {
    for (uint8_t i=0;i<busEndpointCount;++i) {
      const BusEndpoint &ep=busEndpoints[i];
      bool fresh=freshEndpoint(ep,nowMs);
      if (!fresh) continue;
      for (uint8_t j=0;j<ep.count && n<BUS_CANDIDATE_CAPACITY;j++) {
        if (ep.arrivals[j].eta >= now-60) {
          candidates[n++]=ep.arrivals[j];
        }
      }
    }
  }
  busRawArrivalCount=n;
  // Sort first, then dedupe by service identity and close ETA.
  // Each configured route is distinct; stop IDs can differ.
  for (uint8_t i=1;i<n;i++) { Arrival x=candidates[i]; int j=i-1;
    while(j>=0 && candidates[j].eta>x.eta) { candidates[j+1]=candidates[j]; j--; }
    candidates[j+1]=x;
  }
  Arrival chosen[BUS_CANDIDATE_CAPACITY]={}; uint8_t chosenN=0;
  for (uint8_t i=0;i<n;i++) {
    int duplicate=-1;
    for (uint8_t j=0;j<chosenN;j++) if (sameArrival(candidates[i],chosen[j])) { duplicate=j; break; }
    if (duplicate<0) chosen[chosenN++]=candidates[i];
  }
  busSelectorArrivalCount=chosenN;
  for (uint8_t i=1;i<chosenN;i++) { Arrival x=chosen[i]; int j=i-1;
    while(j>=0 && chosen[j].eta>x.eta) { chosen[j+1]=chosen[j]; j--; }
    chosen[j+1]=x;
  }
  displayArrivalCount=0;
  busSameRouteLaterCount=0;
  // The sorted selector list keeps every departure. The physical carousel
  // shows only the earliest departure of each distinct route.
  for(uint8_t i=0;i<chosenN;i++) {
    bool sameRouteEarlier=false;
    for(uint8_t j=0;j<i;j++) {
      if(!strcmp(chosen[j].route,chosen[i].route)) {
        sameRouteEarlier=true; break;
      }
    }
    if(sameRouteEarlier) {
      busSameRouteLaterCount++;
    } else if(displayArrivalCount<BUS_DISPLAY_CAPACITY) {
      displayArrivals[displayArrivalCount++]=chosen[i];
    }
  }
  busSelectionLastRefreshMs=nowMs;
  if (selectedLock) v13Unlock();
  bool kept=false;
  if (hadPrior) for(uint8_t i=0;i<displayArrivalCount;i++)
    if (sameArrival(prior,displayArrivals[i])) { busCarouselIndex=i; kept=true; break; }
  if (!kept) { busCarouselIndex=0; busCarouselMs=millis(); }
  // Interrupt only for a newly selected earliest arrival that improves on the
  // current departure: due within 120 s, or at least 60 s earlier.
  bool newEarliest=displayArrivalCount>0 &&
    (priorCount==0 || !sameArrival(priorList[0],displayArrivals[0]));
  bool earlier=hadPrior && displayArrivals[0].eta<prior.eta;
  bool urgent=newEarliest && earlier &&
    (displayArrivals[0].eta-now<=120 || prior.eta-displayArrivals[0].eta>=60);
  if (urgent) {
    busCarouselIndex=0; busCarouselMs=millis();
  }
  if (displayArrivalCount>1 && millis()-busCarouselMs>=CAROUSEL_MS) {
    busCarouselIndex=(busCarouselIndex+1)%displayArrivalCount; busCarouselMs=millis();
  }
}

// Compact 7-pixel-high glyphs; digits are three pixels wide. Existing clock,
// date, mapper and legacy preview retain their proven 5x7 font.
static uint8_t compactGlyph(char c,uint8_t out[5]) {
  memset(out,0,5);
  switch(c) {
    case '0': out[0]=0x7F;out[1]=0x41;out[2]=0x7F;return 3;
    case '1': out[0]=0x42;out[1]=0x7F;out[2]=0x40;return 3;
    case '2': out[0]=0x79;out[1]=0x49;out[2]=0x4F;return 3;
    case '3': out[0]=0x49;out[1]=0x49;out[2]=0x7F;return 3;
    case '4': out[0]=0x0F;out[1]=0x08;out[2]=0x7F;return 3;
    case '5': out[0]=0x4F;out[1]=0x49;out[2]=0x79;return 3;
    case '6': out[0]=0x7F;out[1]=0x49;out[2]=0x79;return 3;
    case '7': out[0]=0x01;out[1]=0x01;out[2]=0x7F;return 3;
    case '8': out[0]=0x7F;out[1]=0x49;out[2]=0x7F;return 3;
    case '9': out[0]=0x4F;out[1]=0x49;out[2]=0x7F;return 3;
    case 'I': out[0]=0x7F;return 1;
    case 'P': out[0]=0x7F;out[1]=0x09;out[2]=0x0F;return 3;
    case '-': out[0]=0x08;out[1]=0x08;out[2]=0x08;return 3;
    case '%': out[0]=0x63;out[1]=0x13;out[2]=0x08;out[3]=0x64;out[4]=0x63;return 5;
    case ' ': return 2;
  }
  uint8_t wide[5]; getGlyph(c,wide);
  int first=0,last=4; while(first<5 && !wide[first]) first++;
  while(last>=first && !wide[last]) last--;
  if (first>last) return 2;
  uint8_t width=last-first+1;
  for(uint8_t i=0;i<width;i++) out[i]=wide[first+i];
  return width;
}
static int compactWidth(const String &s) {
  int w=0; uint8_t g[5];
  for (unsigned i=0;i<s.length();i++) w+=compactGlyph(s[i],g)+(i?1:0);
  return w;
}
static void drawCompact(int x,int y,const String &s) {
  for(unsigned i=0;i<s.length();i++) {
    uint8_t g[5]; uint8_t w=compactGlyph(s[i],g);
    for(uint8_t col=0;col<w;col++) for(uint8_t row=0;row<7;row++)
      if(g[col]&(1U<<row)) setPixel(x+col,y+row,true);
    x+=w+1;
  }
}
static String etaText(time_t eta) {
  long seconds=(long)(eta-time(nullptr));
  if (seconds<=30) return "NOW";
  long minutes=(seconds+59)/60;
  if (minutes>99) return "99MIN";
  return String(minutes)+"MIN";
}
static const char *busPhysicalLabel();
static void renderLiveBus() {
  clearLogicalDisplay();
  if (time(nullptr)<1700000000) {
    drawCompact(1,1,"SET TIME"); activeSource="BUS TIME NOT SET";
  } else if (displayArrivalCount) {
    const Arrival &a=displayArrivals[busCarouselIndex%displayArrivalCount];
    String left=a.route, right=etaText(a.eta);
    int rw=compactWidth(right);
    if (compactWidth(left)+rw+2<=40) {
      drawCompact(1,1,left); drawCompact(41-rw,1,right);
    } else {
      // Longer configurable route names must not truncate the ETA.
      // Keep the original layout for normal routes; abbreviate only if
      // the full label cannot fit in 42 pixels.
      if(right=="NOW") right="0M";
      else right=right.substring(0,right.length()-3)+"M";
      drawCompact(0,1,left); drawCompact(GRID_WIDTH-compactWidth(right),1,right);
    }
    activeSource="LIVE BUS";
  } else {
    drawCompact(1,1,busPhysicalLabel());
    activeSource="BUS EMPTY";
  }
  renderLogicalToRaw();
}
static void renderDeveloperBusTest() {
  clearLogicalDisplay();
  if (previewTestBusStatus == 0) {
    String right = previewTestEta == 0 ? "NOW" : String(previewTestEta) + "MIN";
    drawCompact(1, 1, previewTestRoute);
    drawCompact(41 - compactWidth(right), 1, right);
  } else {
    const char *labels[] = { "", "WAIT", "NO BUS", "BUS --" };
    drawCompact(1, 1, labels[constrain(previewTestBusStatus, 1, 3)]);
  }
  renderLogicalToRaw();
  activeSource = "PREVIEW BUS TEST";
}
static void renderLiveSensor() {
  clearLogicalDisplay();
  String left="--C",right="--%";
  if(sensorReadingValid()) {
    left=String((int)lroundf(sensorState.temperatureC))+"C";
    right=String(sensorState.humidityPercent)+"%";
  }
  drawCompact(1,1,left); drawCompact(41-compactWidth(right),1,right);
  renderLogicalToRaw(); activeSource="LIVE SENSOR";
}

enum WeatherIcon { ICON_SUN, ICON_PARTLY, ICON_CLOUD, ICON_RAIN, ICON_HEAVY,
  ICON_LIGHTNING, ICON_MOON, ICON_FOG, ICON_WIND };
static WeatherIcon normalizedIcon(int code) {
  ambient::WeatherScene scene=ambient::WX_CLOUD;
  ambient::weatherSceneForHko(code,scene);
  return static_cast<WeatherIcon>(scene);
}
static_assert(int(ICON_SUN)==int(ambient::WX_SUN) && int(ICON_LIGHTNING)==int(ambient::WX_THUNDER)
              && int(ICON_WIND)==int(ambient::WX_WIND),"Weather icon and scene indexes must match");
// 11 x 9 outlined weather glyphs. Clear negative space and separate details
// make the single-color display readable at a distance.
static constexpr int WEATHER_ICON_WIDTH=11, WEATHER_ICON_HEIGHT=9;
static const ambient::WeatherIconRows WEATHER_ICON_BITS = {
  { 0x020, 0x104, 0x070, 0x088, 0x28A, 0x088, 0x070, 0x104, 0x020 }, // Sun
  { 0x008, 0x022, 0x01C, 0x1A2, 0x242, 0x424, 0x410, 0x410, 0x3E0 }, // Partly cloudy
  { 0x000, 0x0E0, 0x110, 0x20C, 0x402, 0x401, 0x401, 0x3FE, 0x000 }, // Cloud
  { 0x0E0, 0x118, 0x204, 0x402, 0x3FC, 0x000, 0x108, 0x084, 0x042 }, // Rain
  { 0x0E0, 0x118, 0x204, 0x402, 0x3FC, 0x000, 0x248, 0x124, 0x092 }, // Heavy rain
  { 0x040, 0x060, 0x030, 0x018, 0x0FC, 0x060, 0x030, 0x018, 0x004 }, // Lightning
  { 0x070, 0x21C, 0x70E, 0x206, 0x006, 0x206, 0x30C, 0x1F8, 0x0F0 }, // Moon
  { 0x000, 0x000, 0x1FE, 0x000, 0x3FC, 0x000, 0x1FE, 0x000, 0x000 }, // Fog
  { 0x180, 0x200, 0x1FE, 0x000, 0x1F8, 0x200, 0x1FE, 0x000, 0x07C } // Wind
};
static void drawWeatherIcon(int x,int y,WeatherIcon icon) {
  for(int row=0;row<WEATHER_ICON_HEIGHT;row++)
    for(int col=0;col<WEATHER_ICON_WIDTH;col++)
      if(WEATHER_ICON_BITS[icon][row]&(1U<<col)) setPixel(x+col,y+row,true);
}
static void renderDeveloperWeatherTest() {
  clearLogicalDisplay();
  if (previewTestWeatherPage == 0) {
    drawWeatherIcon(1, 0, (WeatherIcon)constrain(previewTestIcon, 0, 8));
    String label = String(mockTemperature) + "C";
    drawCompact(41 - compactWidth(label), 1, label);
  } else {
    bool rh=previewTestWeatherPage==2;
    String label = String(rh ? previewTestHumidity : previewTestRain) + "%";
    drawCompact(1, 1, rh ? "RH" : "RAIN");
    drawCompact(41 - compactWidth(label), 1, label);
  }
  renderLogicalToRaw();
  activeSource = "PREVIEW WEATHER TEST";
}
static void renderLiveWeather() {
  WeatherState w={}; if(v13Lock()) { w=weatherState; v13Unlock(); }
  bool current=w.currentValid && millis()-w.currentLastSuccessMs<=WEATHER_FRESH_MS;
  if (v14Cycle.active && v14Cycle.stage==ambient::WEATHER) {
    uint32_t half=v13Config.durations.ms(ambient::WEATHER)/2;
    weatherCarouselIndex=uint32_t(millis()-v14Cycle.started)>=half ? 1 : 0;
  } else if (millis()-weatherCarouselMs>=CAROUSEL_MS) {
    weatherCarouselIndex=(weatherCarouselIndex+1)%2; weatherCarouselMs=millis();
  }
  clearLogicalDisplay();
  if(weatherCarouselIndex==0) {
    if(current) { drawWeatherIcon(1,0,normalizedIcon(w.hkoIconCode));
      String label=String(w.temperatureC)+"C";
      drawCompact(41-compactWidth(label),1,label);
    } else drawCompact(1,1,"--C");
  } else {
    bool humidity=current && w.humidityPercent>=0 && w.humidityPercent<=100;
    String label=humidity ? String(w.humidityPercent)+"%" : "--%";
    drawCompact(1,1,"RH"); drawCompact(41-compactWidth(label),1,label);
  }
  renderLogicalToRaw(); activeSource="LIVE WEATHER";
}
static void drawWeatherSceneFrame(ambient::WeatherScene scene,uint32_t frame) {
  clearLogicalDisplay();
  for (int y=0;y<GRID_HEIGHT;++y) for (int x=0;x<GRID_WIDTH;++x)
    if (ambient::weatherPixel(scene,x,y,frame,WEATHER_ICON_BITS)) setPixel(x,y,true);
  renderLogicalToRaw();
}
static void renderPreviewWeatherAnimation() {
  drawWeatherSceneFrame(static_cast<ambient::WeatherScene>(constrain(previewTestIcon,0,8)),
      uint32_t(millis()-previewAnimationStarted)/100);
  activeSource="PREVIEW WEATHER ANIMATION";
}
static uint32_t animationFrameIntervalMs() {
  return v146NightCycle.active ? ambient::NIGHT_FRAME_MS : ambient::DAY_FRAME_MS;
}
static void renderV14AnimationFrame() {
  uint32_t now=millis();
  v14LastPatternFrameMs=now;
  if(v146NightCycle.active && v146NightCycle.pattern) {
    uint32_t frame=uint32_t(now-v146NightCycle.started)/ambient::NIGHT_FRAME_MS;
    clearLogicalDisplay();
    for(int y=0;y<GRID_HEIGHT;++y) for(int x=0;x<GRID_WIDTH;++x)
      if(ambient::nightPixel(v146NightPattern,x,y,frame,WEATHER_ICON_BITS)) setPixel(x,y,true);
    // Keep the printed night indicator on through every fast animation redraw.
    setSymbol(SYMBOL_SNZ,true);
    renderLogicalToRaw();
    activeSource="NIGHT ANIMATION ";
    activeSource+=ambient::nightPatternName(v146NightPattern);
    return;
  }
  uint32_t frame=uint32_t(now-v14Cycle.started)/ambient::DAY_FRAME_MS;
  if (v144WeatherAnimation) {
    drawWeatherSceneFrame(v144Scene,frame);
    activeSource="AMBIENT WEATHER ";
    activeSource+=ambient::weatherSceneName(v144Scene);
  } else {
    clearLogicalDisplay();
    for(int y=0;y<GRID_HEIGHT;++y) for(int x=0;x<GRID_WIDTH;++x)
      if(ambient::pixel(v14Pattern,x,y,frame)) setPixel(x,y,true);
    renderLogicalToRaw();
    activeSource="AMBIENT ";
    activeSource+=ambient::patternName(v14Pattern);
  }
}
static void renderV13Screen() {
  updateRuntime();
  refreshBusList();
  if (v14DisplayOff) {
    clearLogicalDisplay(); renderLogicalToRaw(); activeSource="DISPLAY OFF";
    return;
  }
  switch(v13Runtime.screen) {
    case SCREEN_BUS: renderLiveBus(); break;
    case SCREEN_WEATHER: renderLiveWeather(); break;
    case SCREEN_SENSOR: renderLiveSensor(); break;
    case SCREEN_ANIMATION: renderV14AnimationFrame(); break;
    default:
      renderClockScreen();
      activeSource="LIVE CLOCK";
  }
  if (v14NightIndicator && !(v13Runtime.screen==SCREEN_ANIMATION && v146NightCycle.active)) {
    setSymbol(SYMBOL_SNZ,true); renderLogicalToRaw();
  }
}

static bool v13DiagnosticsHeld=false;
static unsigned long v13DiagnosticHoldStartedMs=0;
static void holdDiagnosticPreview() {
  v13DiagnosticsHeld=true; v13DiagnosticHoldStartedMs=millis();
}
static void releaseDiagnosticPreview() {
  if (!v13DiagnosticsHeld) return;
  previewLive=false; mapperBlinkEnabled=false; v13DiagnosticsHeld=false;
  renderV13Screen();
}
// Explicit return to live output must also exit the raw/static engineering
// modes, which intentionally outlast ordinary 10-second framebuffer holds.
static void resumeOutput() {
  if (staticDiagActive || rawDiagTarget != 0 || rawDiagSwap) {
    staticDiagActive=false; rawDiagTarget=0; rawDiagSwap=false; rawDiagFirst=false;
    HALF_CLOCK_US=43;
    initialiseBus(U1); initialiseBus(U2); initialiseBus(U4);
  }
  previewLive=false; mapperBlinkEnabled=false; v13DiagnosticsHeld=false;
}
static void resetRemoteForSettings() {
  if (!v13DataMutex) v14Remote=RemoteOverride{};
  else if (xSemaphoreTake(v13DataMutex,portMAX_DELAY)==pdTRUE) {
    v14Remote=RemoteOverride{}; v13Unlock();
  }
  v14BrightnessOverride=-1;
  v14Cycle.reset(); v146NightCycle.reset();
  weatherCarouselIndex=0; weatherCarouselMs=millis();
}
static void checkDiagnosticHoldTimeout() {
  unsigned long hold=previewLive && previewMode==PREVIEW_WEATHER_ANIMATION ? 12000UL : 10000UL;
  if (v13DiagnosticsHeld && millis()-v13DiagnosticHoldStartedMs>=hold)
    releaseDiagnosticPreview();
}
static const char *busPhysicalLabel() {
  if (!busEndpointCount) return "SET BUS";
  if (WiFi.status()!=WL_CONNECTED) return "BUS --";
  bool allAttempted=true,allFreshHealthy=true;
  unsigned long now=millis();
  if(v13Lock()) { for(uint8_t i=0;i<busEndpointCount;++i) {
    const BusEndpoint &ep=busEndpoints[i];
    allAttempted &= ep.lastAttemptMs!=0;
    allFreshHealthy &= ep.healthy && freshEndpoint(ep,now);
  } v13Unlock(); }
  else return "BUS --";
  if (!allAttempted) return "WAIT";
  return allFreshHealthy ? "NO BUS" : "BUS --";
}
static const char *busDataState() {
  if (displayArrivalCount) return "arrivals";
  const char *label=busPhysicalLabel();
  if (!strcmp(label,"SET BUS")) return "not_configured";
  if (!strcmp(label,"WAIT")) return "warming_up";
  if (!strcmp(label,"NO BUS")) return "no_arrivals";
  return "unavailable";
}
static void addJsonString(cJSON *o,const char *k,const char *v) {
  cJSON_AddStringToObject(o,k,v?v:"");
}
static void handleLiveJson() {
  cJSON *root=cJSON_CreateObject();
  addJsonString(root,"firmware",FIRMWARE_VERSION);
  addJsonString(root,"data_sources","Citybus Limited, HKSAR Government (DATA.GOV.HK), Hong Kong Observatory; rain probability derived from Open-Meteo.com (CC BY 4.0, free API non-commercial)");
  addJsonString(root,"configured_mode",modeName(v13Config.mode));
  addJsonString(root,"active_screen",screenName(v13Runtime.screen));
  addJsonString(root,"reason",reasonName(v13Runtime.reason));
  addJsonString(root,"time",getCurrentTimeString().c_str());
  cJSON_AddBoolToObject(root,"time_valid",time(nullptr)>1700000000);
  cJSON_AddNumberToObject(root,"uptime_ms",millis());
  cJSON_AddNumberToObject(root,"brightness",v13Runtime.effectiveBrightness);
  cJSON_AddBoolToObject(root,"diagnostics_held",v13DiagnosticsHeld);
  cJSON_AddBoolToObject(root,"display_off",v14DisplayOff);
  cJSON_AddBoolToObject(root,"night_period",v14Night);
  cJSON_AddBoolToObject(root,"late_night",v148LateNight);
  cJSON_AddBoolToObject(root,"reduced_display_writes",reduceDisplayWrites);
  cJSON_AddBoolToObject(root,"raw_diagnostic",rawDiagTarget!=0 || staticDiagActive);
  cJSON_AddNumberToObject(root,"brightness_override",v14BrightnessOverride);
  const uint32_t remoteNow=millis();
  cJSON *remote=cJSON_AddObjectToObject(root,"remote");
  addJsonString(remote,"effective_mode",modeName(v14Remote.effective(v13Config.mode,remoteNow)));
  cJSON_AddBoolToObject(remote,"active",v14Remote.active);
  uint32_t elapsed=uint32_t(remoteNow-v14Remote.started);
  cJSON_AddNumberToObject(remote,"remaining_seconds",
    v14Remote.active && v14Remote.duration>elapsed ? (v14Remote.duration-elapsed+999)/1000 : 0);
  cJSON *rotation=cJSON_AddObjectToObject(root,"ambient");
  bool nightActive=v146NightCycle.active;
  bool nightPatternActive=nightActive && v146NightCycle.pattern;
  cJSON_AddBoolToObject(rotation,"active",v14Cycle.active || nightActive);
  addJsonString(rotation,"cycle",nightActive?"night":v14Cycle.active?"day":"inactive");
  addJsonString(rotation,"stage",nightActive?(nightPatternActive?"pattern":"clock"):
    v14Cycle.active?ambient::stageName(v14Cycle.stage):"inactive");
  bool patternActive=v14Cycle.active && v14Cycle.stage==ambient::PATTERN;
  addJsonString(rotation,"pattern",nightPatternActive?ambient::nightPatternName(v146NightPattern):
    patternActive?(v144WeatherAnimation?ambient::weatherSceneName(v144Scene):ambient::patternName(v14Pattern)):"");
  addJsonString(rotation,"animation_kind",nightPatternActive?"calm":patternActive?(v144WeatherAnimation?"weather":"abstract"):"");
  cJSON_AddNumberToObject(rotation,"night_clock_seconds",ambient::NIGHT_CLOCK_MS/1000);
  cJSON_AddNumberToObject(rotation,"night_pattern_seconds",ambient::NIGHT_PATTERN_MS/1000);
  cJSON_AddNumberToObject(rotation,"animation_fps",1000/animationFrameIntervalMs());
  cJSON_AddNumberToObject(rotation,"weather_mix_percent",50);
  cJSON_AddNumberToObject(rotation,"clock_seconds",v13Config.durations.clockSeconds);
  cJSON_AddNumberToObject(rotation,"weather_seconds",v13Config.durations.weatherSeconds);
  cJSON_AddNumberToObject(rotation,"pattern_seconds",v13Config.durations.patternSeconds);
  cJSON_AddNumberToObject(rotation,"weather_page",weatherCarouselIndex);
  cJSON *symbols=cJSON_AddObjectToObject(root,"symbols");
  cJSON_AddBoolToObject(symbols,"am",symbolState[SYMBOL_AM]);
  cJSON_AddBoolToObject(symbols,"pm",symbolState[SYMBOL_PM]);
  cJSON_AddBoolToObject(symbols,"zz",symbolState[SYMBOL_SNZ]);
  cJSON_AddBoolToObject(symbols,"alarm1",symbolState[SYMBOL_AL1]);
  cJSON_AddBoolToObject(symbols,"alarm2",symbolState[SYMBOL_AL2]);
  cJSON_AddBoolToObject(symbols,"unknown",symbolState[SYMBOL_STATUS_UNKNOWN]);
  cJSON *commute=cJSON_AddObjectToObject(root,"morning_commute");
  cJSON_AddBoolToObject(commute,"enabled",v13Config.commuteEnabled);
  cJSON_AddNumberToObject(commute,"start_minute",v13Config.commuteStartMinute);
  cJSON_AddNumberToObject(commute,"end_minute",v13Config.commuteEndMinute);
  cJSON_AddNumberToObject(commute,"warmup_minutes",WARMUP_MINUTES);
  cJSON *bus=cJSON_AddObjectToObject(root,"bus");
  addJsonString(bus,"state",busDataState());
  cJSON_AddNumberToObject(bus,"configured_endpoints",busEndpointCount);
  cJSON_AddNumberToObject(bus,"raw_arrival_count",busRawArrivalCount);
  cJSON_AddNumberToObject(bus,"selector_arrival_count",busSelectorArrivalCount);
  cJSON_AddNumberToObject(bus,"same_route_later_count",busSameRouteLaterCount);
  cJSON_AddNumberToObject(bus,"display_arrival_count",displayArrivalCount);
  cJSON_AddNumberToObject(bus,"selection_age_ms",busSelectionLastRefreshMs ? millis()-busSelectionLastRefreshMs : -1);
  cJSON_AddBoolToObject(bus,"selection_lock_failed",busSelectionLockFailed);
  cJSON *arr=cJSON_AddArrayToObject(bus,"arrivals");
  time_t now=time(nullptr);
  for(uint8_t i=0;i<displayArrivalCount;i++) {
    const Arrival &a=displayArrivals[i];
    cJSON *x=cJSON_CreateObject(); cJSON_AddItemToArray(arr,x);
    addJsonString(x,"route",a.route); addJsonString(x,"stop",a.stop);
    addJsonString(x,"destination",a.destination);
    char dir[2]={a.direction,0}; addJsonString(x,"direction",dir);
    cJSON_AddNumberToObject(x,"eta_epoch",(double)a.eta);
    cJSON_AddNumberToObject(x,"seconds_until_eta",(double)(a.eta-now));
  }
  cJSON *endpoints=cJSON_AddArrayToObject(bus,"endpoints");
  if(v13Lock()) { for(uint8_t i=0;i<busEndpointCount;++i) {
    const BusEndpoint &ep=busEndpoints[i];
    cJSON *x=cJSON_CreateObject(); cJSON_AddItemToArray(endpoints,x);
    addJsonString(x,"route",ep.route); addJsonString(x,"stop",ep.stop);
    addJsonString(x,"label",ep.label);
    cJSON_AddBoolToObject(x,"healthy",ep.healthy);
    cJSON_AddNumberToObject(x,"age_ms",ep.everSuccess ? millis()-ep.lastSuccessMs : -1);
    cJSON_AddNumberToObject(x,"count",ep.count);
    cJSON_AddNumberToObject(x,"response_row_count",ep.responseRowCount);
  } v13Unlock(); }
  WeatherState w={}; if(v13Lock()) { w=weatherState; v13Unlock(); }
  cJSON *weather=cJSON_AddObjectToObject(root,"weather");
  cJSON_AddBoolToObject(weather,"current_valid",w.currentValid);
  cJSON_AddBoolToObject(weather,"current_api_healthy",w.currentApiHealthy);
  cJSON_AddNumberToObject(weather,"temperature_c",w.temperatureC);
  cJSON_AddNumberToObject(weather,"hko_icon_code",w.hkoIconCode);
  cJSON_AddNumberToObject(weather,"humidity_percent",w.humidityPercent);
  addJsonString(weather,"temperature_station",w.temperatureStation);
  cJSON_AddNumberToObject(weather,"current_age_ms",w.currentValid ? millis()-w.currentLastSuccessMs : -1);
  cJSON_AddBoolToObject(weather,"rain_valid",w.rainValid);
  cJSON_AddBoolToObject(weather,"rain_api_healthy",w.rainApiHealthy);
  cJSON_AddNumberToObject(weather,"rain_probability_next_2h",w.rainProbabilityNext2h);
  cJSON_AddNumberToObject(weather,"rain_age_ms",w.rainValid ? millis()-w.rainLastSuccessMs : -1);
  cJSON *sensor=cJSON_AddObjectToObject(root,"sensor");
  cJSON_AddBoolToObject(sensor,"valid",sensorReadingValid());
  cJSON_AddBoolToObject(sensor,"has_reading",sensorState.hasReading);
  cJSON_AddBoolToObject(sensor,"mock",true);
  cJSON_AddNumberToObject(sensor,"temperature_c",sensorState.temperatureC);
  cJSON_AddNumberToObject(sensor,"humidity_percent",sensorState.humidityPercent);
  cJSON_AddNumberToObject(sensor,"age_ms",sensorState.hasReading ? millis()-sensorState.lastUpdateMillis : -1);
  cJSON *fb=cJSON_AddObjectToObject(root,"framebuffer");
  cJSON_AddNumberToObject(fb,"width",GRID_WIDTH);
  cJSON_AddNumberToObject(fb,"height",GRID_HEIGHT);
  addJsonString(fb,"source",activeSource.c_str());
  cJSON *rows=cJSON_AddArrayToObject(fb,"rows");
  for(int y=0;y<GRID_HEIGHT;y++) { char line[GRID_WIDTH+1];
    for(int x=0;x<GRID_WIDTH;x++) line[x]=getPixel(x,y)?'1':'0';
    line[GRID_WIDTH]=0; cJSON_AddItemToArray(rows,cJSON_CreateString(line));
  }
  char raw[33];
  for(int driver=0;driver<3;driver++) {
    const uint8_t *frame=frameForDriver(driver);
    for(int i=0;i<16;i++) snprintf(raw+i*2,3,"%02X",frame[i]);
    cJSON_AddStringToObject(fb,driver==0?"u1":driver==1?"u2":"u4",raw);
  }
  char *body=cJSON_PrintUnformatted(root);
  if(body) { server.send(200,"application/json",body); cJSON_free(body); }
  else server.send(500,"text/plain","JSON allocation failed");
  cJSON_Delete(root);
}
static String minuteAsTime(int minute) {
  char b[6]; snprintf(b,sizeof(b),"%02d:%02d",minute/60,minute%60); return String(b);
}
static String dashboardStyle() {
  return R"rawliteral(<style>
  body{max-width:720px;margin:18px auto;background:#f3f2ed;color:#222522}
  .dash-top{display:flex;align-items:center;justify-content:space-between;gap:12px;margin:12px 0}
  .dash-top h1{font-size:24px;margin:0}
  .dash-top small,.muted{color:#63685f;font-size:13px}
  .dash-nav{display:grid;grid-template-columns:repeat(4,1fr);gap:4px;padding:4px;background:#e6e7e0;border-radius:12px;margin:0 0 16px}
  .dash-nav a{padding:11px 3px;font-weight:600;text-align:center;text-decoration:none;color:#4d554b;border-radius:8px;font-size:14px}
  .dash-nav a.active{background:#fff;color:#172e25}
  .dash .card{padding:16px;border:1px solid #e0e2d8}
  .dash h2{font-size:17px;margin:0 0 12px}
  .dash p{margin:7px 0 12px}
  .dash .button,.dash button{background:#354d3d;color:#fff}
  .dash .secondary{background:#e6e7e0;color:#29342c}
  .dash form{margin:0}
  .dash .actions{display:grid;grid-template-columns:repeat(3,1fr);gap:7px;margin-top:12px}
  .dash .actions button,.dash .actions a{margin:0;text-align:center;display:block;padding:12px 6px}
  .dash .actions button.selected{background:#172e25;box-shadow:inset 0 0 0 2px #9ab68b}
  .dash .two{display:grid;grid-template-columns:1fr 1fr;gap:10px}
  .dash .status{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:12px}
  .dash .status strong{font-size:19px}
  .dash .matrix{background:#171916;gap:2px;padding:7px;border-radius:8px}
  .dash .pixel{background:#30342e;border-radius:50%}
  .dash .pixel.on{background:#f7e9c9}
  .dash .toolrow{display:flex;flex-wrap:wrap;gap:8px}
  .dash .toolrow a,.dash .toolrow button{margin:0}
  .dash .footer{font-size:12px;color:#74786e;text-align:center;margin:16px 0}
  @media(max-width:400px){body{padding:0 10px}.dash .card{padding:12px}.dash .actions{grid-template-columns:repeat(2,1fr)}}
  </style>)rawliteral";
}
static void dashboardNav(String &p,int selected) {
  const char *labels[]={"Home","Schedule","Settings","Tools"};
  const char *urls[]={"/","/?page=schedule","/?page=settings","/?page=tools"};
  p+="<nav class='dash-nav'>";
  for(int i=0;i<4;++i) {
    p+="<a href='"; p+=urls[i]; p+="'";
    if(i==selected) p+=" class='active' aria-current='page'";
    p+=">";p+=labels[i];p+="</a>";
  }
  p+="</nav>";
}
static void dashboardHome(String &p) {
  p+="<div class='card'><div class='status'><div><div class='muted'>Current display</div><strong>";
  p+=v14DisplayOff?"OFF":screenName(v13Runtime.screen);
  p+="</strong></div><div class='muted'>";
  p+=getCurrentTimeString();p+="</div></div>";
  appendMatrixPreview(p);
  p+="<p class='muted'>Display snapshot &middot; ";
  p+=modeName(v14Remote.effective(v13Config.mode,millis()));
  p+=" &middot; Level "; p+=String(v13Runtime.effectiveBrightness); p+="</p>";
  p+=apiAttribution();
  if(staticDiagActive || rawDiagTarget!=0) {
    p+="<p class='warning'>Raw diagnostic active; preview may differ from the physical display.</p><form method='POST' action='/resume-live'><button>Resume live</button></form>";
  }
  if(setupAPActive || WiFi.status()!=WL_CONNECTED)
    p+="<p><a href='/?page=settings'>Configure Wi-Fi</a></p>";
  p+="<div class='toolrow'><form method='POST' action='/control'><button name='action' value='";
  p+=v14DisplayOff?"on'>Turn display on":"off'>Turn display off";p+="</button></form>";
  p+="<a class='button secondary' href='/'>Refresh</a></div></div>";
  p+="<div class='card'><h2>Quick mode</h2><form method='POST' action='/control'>";
  p+="<label>Override duration</label><select name='duration'><option value='60'>1 minute</option><option value='300'>5 minutes</option><option value='0'>Until changed</option></select><div class='actions'>";
  const char *modes[]={"AUTO","CLOCK","BUS","WEATHER","SENSOR","NIGHT"};
  const char *labels[]={"Auto","Clock","Bus","Weather","Sensor (mock)","Night"};
  ConfiguredMode current=v14Remote.effective(v13Config.mode,millis());
  for(int i=0;i<6;++i) {
    p+="<button name='action' value='";p+=modes[i];p+="'";
    if(current==parseMode(modes[i]))p+=" class='selected'";
    p+=">";p+=labels[i];p+="</button>";
  }
  p+="</div></form><p class='muted'>Timed overrides return to Auto. Restart restores the saved mode in Settings.</p>";
  uint32_t elapsed=uint32_t(millis()-v14Remote.started);
  if(v14Remote.active && v14Remote.duration>elapsed) {
    p+="<p class='muted'>Auto resumes in ";p+=String((v14Remote.duration-elapsed+999)/1000);p+=" seconds at page load.</p>";
  }
  p+="</div><div class='card'><h2>Temporary brightness</h2><form method='POST' action='/control'>";
  p+="<label>Level (0 dimmest, 7 brightest)</label><input name='level' type='number' min='0' max='7' required value='";
  p+=String(v14BrightnessOverride>=0?v14BrightnessOverride:v13Runtime.effectiveBrightness);
  p+="'><button name='action' value='brightness'>Set brightness</button><button class='secondary' name='action' value='brightness-auto'>Use schedule</button></form><p class='muted'>Resets when night begins and at 01:00 during night. Animations follow the clock brightness.</p></div>";
}
static void dashboardSchedule(String &p) {
  p+="<div class='card'><h2>Morning bus</h2><form method='POST' action='/save-auto'><label><input style='width:auto' type='checkbox' name='busEnabled' ";
  if(morningBusEnabled)p+="checked";
  p+="> Enable commute window</label><div class='two'><div><label>Start</label><input required type='time' name='busStart' value='";
  p+=morningBusStart;p+="'></div><div><label>End</label><input required type='time' name='busEnd' value='";
  p+=morningBusEnd;p+="'></div></div><button>Save commute</button></form></div>";
  p+="<div class='card'><h2>Citybus routes</h2><p class='muted'>Enter up to three distinct Citybus route numbers and six-digit stop IDs. Leave every route blank to disable bus data.</p><form method='POST' action='/save-bus-routes'>";
  for(uint8_t i=0;i<BUS_ENDPOINT_COUNT;++i) {
    p+="<div class='two'><div><label>Route ";p+=String(i+1);p+="</label><input name='route";
    p+=String(i);p+="' maxlength='5' value='";if(i<busEndpointCount)p+=busEndpoints[i].route;
    p+="'></div><div><label>Stop ID</label><input name='stop";p+=String(i);
    p+="' inputmode='numeric' maxlength='6' value='";
    p+=i<busEndpointCount?busEndpoints[i].stop:"";p+="'></div></div>";
  }
  p+="<button>Save routes &amp; restart</button></form><p class='muted'>The clock restarts to clear the previous ETA cache.</p></div>";
  p+="<div class='card'><h2>Night</h2><form method='POST' action='/save-night'><div class='two'><div><label>Start</label><input required type='time' name='start' value='";
  p+=minuteAsTime(v13Config.nightStartMinute);p+="'></div><div><label>End</label><input required type='time' name='end' value='";
  p+=minuteAsTime(v13Config.nightEndMinute);p+="'></div></div><button>Save night period</button></form><p class='muted'>4 min clock, then 24 s of calm animation at half speed. Uses night brightness, then late-night brightness from 01:00.</p></div>";
  p+="<div class='card'><h2>Ambient rotation</h2><p class='muted'>Outside commute and night: clock, weather, clock, animation. Weather-responsive 50% / abstract 50% when fresh weather is available.</p><form method='POST' action='/save-ambient'>";
  p+="<label>Each clock block (seconds)</label><input type='number' required min='5' max='3600' name='clock' value='"+String(v13Config.durations.clockSeconds)+"'>";
  p+="<label>Weather (seconds)</label><input type='number' required min='10' max='60' name='weather' value='"+String(v13Config.durations.weatherSeconds)+"'>";
  p+="<label>Animation (seconds)</label><input type='number' required min='3' max='30' name='pattern' value='"+String(v13Config.durations.patternSeconds)+"'>";
  p+="<button>Save rotation</button></form></div>";
}
static void dashboardSettings(String &p) {
  p+="<div class='card'><h2>Saved display settings</h2><form method='POST' action='/save-display'><label>Default mode</label><select name='mode'>";
  const char *modes[]={"AUTO","CLOCK","BUS","WEATHER","SENSOR"};
  for(const char *m:modes) {
    p+="<option value='";p+=m;p+="'";p+=optionSelected(displayMode==m);p+=">";p+=m;p+="</option>";
  }
  p+="</select><div class='two'><div><label>Day level (0-7)</label><input required name='brightness' type='number' min='0' max='7' value='"+String(brightness)+"'></div>";
  p+="<div><label>Night level (0-7)</label><input required name='nightBrightness' type='number' min='0' max='7' value='"+String(nightBrightness)+"'></div></div>";
  p+="<label>After 01:00 during night (0-7)</label><input required name='lateNightBrightness' type='number' min='0' max='7' value='"+String(lateNightBrightness)+"'>";
  p+="<label><input style='width:auto' type='checkbox' name='reduceWrites' ";
  if(reduceDisplayWrites)p+="checked";
  p+="> Reduce redundant display writes (experimental)</label><p class='muted'>May reduce flicker. Uncheck to restore continuous refresh.</p><button>Save display</button></form></div>";
  p+="<div class='card'><h2>Wi-Fi</h2><p class='muted'>";
  p+=setupAPActive?"Setup access point":WiFi.status()==WL_CONNECTED?"Connected":"Disconnected";
  p+=" &middot; ";p+=setupAPActive?WiFi.softAPIP().toString():WiFi.localIP().toString();
  p+="</p><form method='POST' action='/save-wifi'><label>Network name</label><input required name='ssid' value='";
  p+=htmlEscape(wifiSSID);
  p+="'><label>Password</label><input type='password' name='password' placeholder='Leave blank to keep password for same network'><button>Save &amp; restart</button></form></div>";
}
static void dashboardTools(String &p) {
  p+="<div class='card'><h2>Display diagnostics</h2><div class='actions'>";
  p+="<a class='button' href='/preview'>Screen preview</a><a class='button secondary' href='/test'>Physical test</a>";
  p+="<a class='button secondary' href='/live'>Live dashboard</a><a class='button secondary' href='/preview/bus'>Bus preview</a><a class='button secondary' href='/preview/weather'>Weather preview</a></div>";
  p+="<form method='POST' action='/resume-live'><button>Resume live output</button></form><p class='muted'>Framebuffer: ";
  p+=htmlEscape(activeSource);p+="</p></div><div class='card'><h2>System</h2>";
  p+="<a class='button' href='/update'>Firmware update</a><form method='POST' action='/resync'><button class='secondary'>Resync time</button></form>";
  p+="<form method='POST' action='/restart'><button class='secondary'>Restart clock</button></form><p><a href='/live.json'>Raw live JSON</a></p></div>";
}
static void renderDashboard() {
  releaseDiagnosticPreview();
  String tab=server.arg("page");
  int selected=tab=="schedule"?1:tab=="settings"?2:tab=="tools"?3:0;
  String p;
  p.reserve(selected==0?20000:10000);
  p+="<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'><title>IKEA Smart Clock</title>";
  p+=commonStyle();p+=dashboardStyle();p+="</head><body class='dash'><div class='dash-top'><h1>IKEA Smart Clock</h1><small>";
  p+=setupAPActive?"Setup AP":WiFi.status()==WL_CONNECTED?"Wi-Fi connected":"Offline";
  p+="</small></div>";
  dashboardNav(p,selected);
  switch(selected) {
    case 1: dashboardSchedule(p); break;
    case 2: dashboardSettings(p); break;
    case 3: dashboardTools(p); break;
    default: dashboardHome(p); break;
  }
  p+="<div class='footer'>Firmware v";p+=FIRMWARE_VERSION;p+=" &middot; San Ngan Photography<br>Arduino-ESP32 contributors (LGPL-2.1-or-later) &middot; <a href='https://github.com/christmaslight/kortlinje-smart-clock-hk/blob/main/THIRD_PARTY_NOTICES.md'>Third-party licences &amp; source</a></div></body></html>";
  server.send(200,"text/html",p);
}
static void handleSaveBusRoutes() {
  if(firmwareUpdateInProgress) {server.send(503,"text/plain","Firmware update in progress");return;}
  String raw;
  for(uint8_t i=0;i<BUS_ENDPOINT_COUNT;++i) {
    String route=server.arg((String("route")+String(i)).c_str());
    route.trim();
    if(!route.length())continue;
    BusRouteEntry e={};
    if(!normalizeBusEntry(route,server.arg((String("stop")+String(i)).c_str()),e)) {
      server.send(400,"text/plain","Use a route of 1-5 letters/digits and a six-digit stop ID");return;
    }
    if(raw.length())raw+=";";
    raw+=e.route;raw+=",";raw+=e.stop;
  }
  BusRouteEntry entries[BUS_ENDPOINT_COUNT]={};uint8_t count=0;
  if(!parseBusConfig(raw,entries,count)) {
    server.send(400,"text/plain","Enter up to 3 distinct Citybus routes");return;
  }
  if(!preferences.begin("kortcfg",false)) {server.send(500,"text/plain","Settings storage unavailable");return;}
  if(!raw.length())raw="-";
  bool ok=preferences.putString("busfeeds",raw)>0 && preferences.getString("busfeeds","")==raw;
  preferences.end();
  if(!ok) {server.send(500,"text/plain","Route settings not saved");return;}
  server.send(200,"text/html","<!doctype html><meta name='viewport' content='width=device-width,initial-scale=1'><meta http-equiv='refresh' content='10;url=/?page=schedule'><h2>Bus routes saved</h2><p>The clock is restarting. Return to Schedule in a few seconds.</p><a href='/?page=schedule'>Return to Schedule</a>");
  delay(800);ESP.restart();
}
static void handleSaveNight() {
  String s=server.arg("start"),e=server.arg("end");
  if(!validTimeString(s) || !validTimeString(e) || s==e) {
    server.send(400,"text/plain","Enter distinct HH:MM times"); return;
  }
  preferences.begin("kortcfg",false);
  preferences.putString("nightst",s); preferences.putString("nightend",e);
  preferences.end(); loadV13Config();
  server.sendHeader("Location","/?page=schedule"); server.send(303,"text/plain","");
}
static bool readBoundedArg(const char *key,int low,int high,int &out) {
  String arg=server.arg(key);
  if (!arg.length() || arg.length()>5) return false;
  for (unsigned i=0;i<arg.length();++i) if (arg[i]<'0' || arg[i]>'9') return false;
  out=arg.toInt(); return out>=low && out<=high;
}
static void handleSaveAmbient() {
  int c,w,p;
  if (!readBoundedArg("clock",5,3600,c) || !readBoundedArg("weather",10,60,w) ||
      !readBoundedArg("pattern",3,30,p)) {
    server.send(400,"text/plain","Invalid rotation durations"); return;
  }
  preferences.begin("kortcfg",false);
  preferences.putUInt("ambclk",c); preferences.putUInt("ambwx",w); preferences.putUInt("ambpat2",p);
  preferences.end();
  loadV13Config(); resumeOutput(); renderV13Screen();
  server.sendHeader("Location","/?page=schedule"); server.send(303,"text/plain","");
}
// Legacy bookmark continues to load daily controls, now in the Home dashboard.
static void handleControlPage() { renderDashboard(); }
static void handleControlAction() {
  String action=server.arg("action");
  if (action=="off" || action=="on") {
    v14DisplayOff=action=="off";
    v14Cycle.reset(); v146NightCycle.reset();
  } else if (action=="brightness-auto") {
    v14BrightnessOverride=-1;
  } else if (action=="brightness") {
    int level;
    if (!readBoundedArg("level",0,7,level)) {
      server.send(400,"text/plain","Brightness must be 0 to 7"); return;
    }
    v14BrightnessOverride=level;
  } else if (action=="AUTO" || action=="CLOCK" || action=="BUS" ||
             action=="WEATHER" || action=="SENSOR" || action=="NIGHT") {
    int seconds;
    if (!readBoundedArg("duration",0,300,seconds) || (seconds!=0 && seconds!=60 && seconds!=300)) {
      server.send(400,"text/plain","Invalid override duration"); return;
    }
    if (!v13Lock()) { server.send(503,"text/plain","Clock busy, try again"); return; }
    v14Remote.active=true;
    v14Remote.mode=parseMode(action);
    v14Remote.started=millis();
    v14Remote.duration=action=="AUTO"?0:uint32_t(seconds)*1000;
    v13Unlock();
    v14DisplayOff=false;
    v14Cycle.reset(); v146NightCycle.reset();
    weatherCarouselIndex=0; weatherCarouselMs=millis();
  } else { server.send(400,"text/plain","Unknown action"); return; }
  resumeOutput(); renderV13Screen();
  server.sendHeader("Location","/"); server.send(303,"text/plain","");
}
static void handleLivePage() {
  releaseDiagnosticPreview();
  String p="<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  p+="<title>Clock live</title>"+commonStyle()+"</head><body><h1>Clock live</h1>";
  p+="<p><a href='/'>Home</a> | <a href='/?page=settings'>Settings</a> | <a href='/preview/bus'>Bus preview</a> | <a href='/preview/weather'>Weather preview</a></p>";
  p+=apiAttribution();
  p+="<pre id='data'>Loading...</pre><script>async function tick(){try{const r=await fetch('/live.json');document.getElementById('data').textContent=JSON.stringify(await r.json(),null,2)}catch(e){document.getElementById('data').textContent=String(e)}}tick();setInterval(tick,2000)</script></body></html>";
  server.send(200,"text/html",p);
}
static void handleActualPreview(bool bus) {
  releaseDiagnosticPreview();
  bool oldGrid[GRID_PIXELS]; bool oldSymbols[SYMBOL_COUNT];
  uint8_t oldU1[16],oldU2[16],oldU4[16]; String oldSource=activeSource;
  uint8_t oldWeatherIndex=weatherCarouselIndex;
  unsigned long oldWeatherMs=weatherCarouselMs;
  memcpy(oldGrid,logicalGrid,sizeof(oldGrid)); memcpy(oldSymbols,symbolState,sizeof(oldSymbols));
  memcpy(oldU1,frameU1,16); memcpy(oldU2,frameU2,16); memcpy(oldU4,frameU4,16);
  if(bus) renderLiveBus(); else renderLiveWeather();
  String p="<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  p+="<title>Actual framebuffer</title>"+commonStyle()+"</head><body><h1>";
  p+=bus?"Bus":"Weather"; p+=" framebuffer</h1><p><a href='/?page=tools'>Tools</a> | <a href='/live'>Live</a></p>";
  appendMatrixPreview(p); p+=apiAttribution(); p+="</body></html>";
  memcpy(logicalGrid,oldGrid,sizeof(oldGrid)); memcpy(symbolState,oldSymbols,sizeof(oldSymbols));
  memcpy(frameU1,oldU1,16); memcpy(frameU2,oldU2,16); memcpy(frameU4,oldU4,16);
  activeSource=oldSource;
  weatherCarouselIndex=oldWeatherIndex; weatherCarouselMs=oldWeatherMs;
  server.send(200,"text/html",p);
}
static void handleResumeLive() {
  resumeOutput();
  renderV13Screen();
  server.sendHeader("Location","/"); server.send(303,"text/plain","");
}

