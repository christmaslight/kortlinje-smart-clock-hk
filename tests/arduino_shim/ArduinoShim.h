#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <map>
#include <functional>
#include <type_traits>
using std::min;
using std::max;
template<class A,class B,class C> A constrain(A v,B lo,C hi) {return v<(A)lo?(A)lo:v>(A)hi?(A)hi:v;}
constexpr int HIGH=1, LOW=0, OUTPUT=1, INPUT=0, HEX=16, DEC=10, WIFI_OFF=0, WIFI_STA=1, WIFI_AP=2, WL_CONNECTED=3;
unsigned long fakeNow=100000;
int fakeHour=12, fakeMinute=0, fakeSecond=0;
bool fakeTimeValid=true;
class String {
  std::string s;
public:
  String()=default;
  String(const char *p):s(p?p:""){}
  String(const std::string&v):s(v){}
  String(char v):s(1,v){}
  template<class T,typename std::enable_if<std::is_integral<T>::value,int>::type=0> String(T v, int base=10) {char b[64];if(base==16)snprintf(b,sizeof(b),"%llx",(unsigned long long)v);else snprintf(b,sizeof(b),"%lld",(long long)v);s=b;}
  String(float v,int prec=2){char b[64];snprintf(b,sizeof(b),"%.*f",prec,v);s=b;}
  const char*c_str()const{return s.c_str();}
  unsigned length()const{return s.size();}
  char charAt(unsigned i)const{return i<s.size()?s[i]:0;}
  char operator[](unsigned i)const{return charAt(i);}
  void reserve(size_t n){s.reserve(n);}
  String substring(unsigned a,unsigned b=~0u)const{return a<=s.size()?s.substr(a,b-a):"";}
  long toInt()const{return std::strtol(s.c_str(),nullptr,10);}
  void trim(){size_t a=s.find_first_not_of(" \r\t\n"),b=s.find_last_not_of(" \r\t\n");s=a==std::string::npos?"":s.substr(a,b-a+1);}
  void toUpperCase(){for(char&c:s)c=std::toupper(c);}
  void replace(const String&a,const String&b){size_t p=0;while((p=s.find(a.s,p))!=std::string::npos){s.replace(p,a.s.size(),b.s);p+=b.s.size();}}
  String&operator+=(const String&b){s+=b.s;return *this;}
  friend String operator+(String a,const String&b){return a+=b;}
  friend bool operator==(const String&a,const String&b){return a.s==b.s;}
  friend bool operator!=(const String&a,const String&b){return !(a==b);}
  friend bool operator<(const String&a,const String&b){return a.s<b.s;}
};
inline unsigned long millis(){return fakeNow;}
inline void delay(unsigned long){}
inline void delayMicroseconds(unsigned){}
inline void pinMode(int,int){}
inline unsigned long fakeDigitalWrites=0;
inline void digitalWrite(int,int){++fakeDigitalWrites;}
inline bool getLocalTime(tm*t,uint32_t=5000){*t={};t->tm_hour=fakeHour;t->tm_min=fakeMinute;t->tm_sec=fakeSecond;t->tm_mday=26;t->tm_mon=11;t->tm_year=126;return fakeTimeValid;}
inline void configTzTime(const char*,const char*,const char*,const char*){}
inline size_t strlcpy(char*d,const char*s,size_t n){size_t l=strlen(s);if(n){memcpy(d,s,min(n-1,l));d[min(n-1,l)]=0;}return l;}
using TickType_t=unsigned;using SemaphoreHandle_t=void*;using TaskHandle_t=void*;
constexpr unsigned pdTRUE=1,portMAX_DELAY=~0u;
inline unsigned pdMS_TO_TICKS(unsigned n){return n;}
inline int xSemaphoreTake(void*,unsigned){return 1;}
inline void xSemaphoreGive(void*){}
inline void*xSemaphoreCreateMutex(){return (void*)1;}
inline void vTaskDelay(unsigned){}
template<class...T> void xTaskCreatePinnedToCore(T...){}
struct IPAddress{String toString(){return "192.168.1.2";}};
struct WiFiType{int status(){return WL_CONNECTED;}bool mode(int){return true;}void persistent(bool){}void begin(const char*,const char*){}template<class...T>void disconnect(T...){}bool reconnect(){return true;}int RSSI(){return -55;}IPAddress localIP(){return{};}IPAddress softAPIP(){return{};}bool softAP(const char*,const char*){return true;}}WiFi;
struct Preferences{
 std::map<String,String> vals;
 bool begin(const char*,bool=false){return true;}void end(){}
 String getString(const char*k,const char*d=""){return vals.count(k)?vals[k]:String(d);}
 int getInt(const char*k,int d=0){return vals.count(k)?vals[k].toInt():d;}
 unsigned getUInt(const char*k,unsigned d=0){return vals.count(k)?vals[k].toInt():d;}
 bool getBool(const char*k,bool d=false){return vals.count(k)?vals[k].toInt()!=0:d;}
 size_t putString(const char*k,const String&v){vals[k]=v;return v.length();}
 void putInt(const char*k,int v){vals[k]=String(v);}
 void putUInt(const char*k,unsigned v){vals[k]=String(v);}
 void putBool(const char*k,bool v){vals[k]=String(int(v));}
};
enum HTTPMethod{HTTP_GET,HTTP_POST};
enum HTTPAuthMethod{BASIC_AUTH,DIGEST_AUTH};
enum UploadStatus{UPLOAD_FILE_START,UPLOAD_FILE_WRITE,UPLOAD_FILE_END,UPLOAD_FILE_ABORTED};
struct HTTPUpload{UploadStatus status=UPLOAD_FILE_START;String filename;size_t totalSize=0,currentSize=0;uint8_t*buf=nullptr;};
struct WebServer{
 std::map<String,String> args;
 String lastBody,lastLocation;int lastStatus=0;
 String host="ikea-clock.local",origin=""; bool authOK=true;
 std::map<std::pair<std::string,HTTPMethod>,std::function<void()>> handlers;
 WebServer(int){}template<class F,class...T>void on(const char*path,HTTPMethod method,F f,T...){handlers[{path,method}]=f;}
 void collectHeaders(const char**,size_t){} String hostHeader(){return host;} String header(const char*){return origin;}
 void begin(){}void handleClient(){}bool hasArg(const char*k){return args.count(k);}
 String arg(const char*k){return args.count(k)?args[k]:String();}
 bool authenticate(const char*,const char*){return authOK;}void requestAuthentication(HTTPAuthMethod=BASIC_AUTH,const char* = nullptr,const String& = String()){lastStatus=401;}
 void sendHeader(const char*,const String&v){lastLocation=v;}
 void send(int status,const char*,const String&body){lastStatus=status;lastBody=body;}
 HTTPUpload &upload(){static HTTPUpload u;return u;}
};
struct MDNSType{bool begin(const char*){return true;}void end(){}template<class...T>void addService(T...){}}MDNS;
struct ESPType{int restarts=0;void restart(){++restarts;}}ESP;
struct SerialType{void begin(int){}int available(){return 0;}int read(){return -1;}template<class...T>void print(T...){}template<class...T>void println(T...){}}Serial0;
constexpr size_t UPDATE_SIZE_UNKNOWN=0;
struct UpdateType{int begins=0,writes=0,ends=0,aborts=0;bool begin(size_t){++begins;return true;}void abort(){++aborts;}bool end(bool){++ends;return true;}bool hasError(){return false;}void printError(SerialType&){}size_t write(uint8_t*,size_t n){++writes;return n;}}Update;
struct WiFiClientSecure{void setCACert(const char*){}void setTimeout(int){}};
struct HTTPClient{void setTimeout(int){}void setConnectTimeout(int){}bool begin(WiFiClientSecure&,const String&){return false;}int GET(){return 0;}String getString(){return "";}void end(){}};
inline uint32_t esp_random(){static uint32_t n=0x927615ac; n=n*1664525+1013904223;return n;}
struct cJSON{cJSON*child,*next; char*valuestring; int valueint; double valuedouble;};
inline cJSON*cJSON_GetObjectItemCaseSensitive(const cJSON*,const char*){return nullptr;}
inline bool cJSON_IsString(const cJSON*){return false;}inline bool cJSON_IsNumber(const cJSON*){return false;}inline bool cJSON_IsArray(const cJSON*){return false;}
inline cJSON*cJSON_Parse(const char*){return nullptr;}inline int cJSON_GetArraySize(const cJSON*){return 0;}
inline cJSON*cJSON_CreateObject(){return nullptr;}inline cJSON*cJSON_CreateString(const char*){return nullptr;}
inline void cJSON_Delete(cJSON*){}inline void cJSON_free(void*){}
inline cJSON*cJSON_AddObjectToObject(cJSON*,const char*){return nullptr;}inline cJSON*cJSON_AddArrayToObject(cJSON*,const char*){return nullptr;}
template<class...T>void cJSON_AddItemToArray(T...){}template<class...T>void cJSON_AddStringToObject(T...){}template<class...T>void cJSON_AddBoolToObject(T...){}template<class...T>void cJSON_AddNumberToObject(T...){}
inline char*cJSON_PrintUnformatted(cJSON*){return nullptr;}
inline bool isDigit(char c){return std::isdigit((unsigned char)c);}
inline bool isAlphaNumeric(char c){return std::isalnum((unsigned char)c);}
