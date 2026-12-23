#include <WiFi.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <time.h>

TFT_eSPI tft = TFT_eSPI();
// Talywain, Pontypool
const char* WEATHER_URL = "https://api.open-meteo.com/v1/forecast?latitude=51.728&longitude=-3.080&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset&timezone=Europe%2FLondon&forecast_days=1";

String describe(int c);
String sunriseStr="",sunsetStr=""; float tempNow=NAN, humidity=NAN, wind=NAN, tMax=NAN, tMin=NAN; int rainChance=-1, wcode=-1;
unsigned long lastWeather=0, lastDraw=0, lastBus=0; String lastMin=""; int screen=0; unsigned long lastSwap=0;
float busDistNewport=-1,busDistBlaen=-1; int busEtaNewport=-1,busEtaBlaen=-1; String busDestN="",busDestB="";
float rain15[16]={0}; unsigned long lastRain=0; int lastAlarmEta=-1;
const char* RAIN_URL="https://api.open-meteo.com/v1/forecast?latitude=51.728&longitude=-3.080&minutely_15=precipitation&forecast_minutely_15=16&timezone=Europe%2FLondon";
void fetchRain(){
  if(WiFi.status()!=WL_CONNECTED) return;
  HTTPClient http; http.begin(RAIN_URL); http.setTimeout(8000);
  if(http.GET()==200){ JsonDocument doc;
    if(!deserializeJson(doc,http.getString())){
      JsonArray a=doc["minutely_15"]["precipitation"];
      for(int i=0;i<16 && i<(int)a.size();i++) rain15[i]=a[i];
    } }
  http.end(); lastRain=millis();
}
void drawRain(){
  struct tm t; if(!getLocalTime(&t)) return;
  char hm[6]; strftime(hm,sizeof(hm),"%H:%M",&t);
  for(int y=0;y<240;y++){ tft.drawFastHLine(0,y,320,tft.color565(8,18+y/6,55+y/3)); }
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(TFT_CYAN); tft.drawString("RAIN RADAR TALYWAIN",160,6,4);
  tft.setTextColor(TFT_WHITE); tft.drawString(hm,160,34,6);
  int firstRain=-1; for(int i=0;i<16;i++) if(rain15[i]>0.05){firstRain=i;break;}
  char buf[64];
  if(firstRain==0){ tft.setTextColor(TFT_CYAN); tft.drawString("Raining now, love",160,78,4); }
  else if(firstRain>0){ snprintf(buf,sizeof(buf),"Rain in about %d min",firstRain*15); tft.setTextColor(TFT_YELLOW); tft.drawString(buf,160,78,4); }
  else { tft.setTextColor(TFT_GREEN); tft.drawString("Dry for next 4 hours",160,78,4); }
  // bars next 4 hours, each 15 min
  for(int i=0;i<16;i++){
    int x=28+i*17; int h=constrain((int)(rain15[i]*60),2,70);
    uint16_t col=rain15[i]>0.5?TFT_BLUE:(rain15[i]>0.05?TFT_CYAN:TFT_DARKGREY);
    tft.fillRoundRect(x,190-h,12,h,3,col);
  }
  tft.drawFastHLine(20,192,280,TFT_WHITE);
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(TL_DATUM); tft.drawString("Now",24,198,2);
  tft.setTextDatum(TC_DATUM); tft.drawString("+2h",160,198,2);
  tft.setTextDatum(TR_DATUM); tft.drawString("+4h",296,198,2);
  tft.setTextDatum(TC_DATUM); tft.setTextColor(TFT_YELLOW);
  tft.drawString(firstRain>=0?"Take a coat to the bus stop":"No coat needed, love",160,218,2);
}
const char* BUS_URL="https://bustimes.org/vehicles.json?ymax=51.80&xmax=-2.98&ymin=51.60&xmin=-3.16";
void fetchBus(){
  if(WiFi.status()!=WL_CONNECTED) return;
  HTTPClient http; http.begin(BUS_URL); http.setTimeout(8000);
  http.addHeader("User-Agent","AndrewWeatherClock/1.0");
  if(http.GET()==200){
    JsonDocument doc;
    if(!deserializeJson(doc,http.getString())){
      busDistNewport=busDistBlaen=-1;
      for(JsonObject v: doc.as<JsonArray>()){
        if(String(v["service"]["line_name"]| "")!="X24") continue;
        float lon=v["coordinates"][0], lat=v["coordinates"][1];
        float dlat=(lat-51.728)*111.0, dlon=(lon+3.080)*69.0;
        float dist=sqrt(dlat*dlat+dlon*dlon);
        String dest=v["destination"]|"";
        int eta=max(1,(int)round(dist/25.0*60));
        if(dest=="Newport"||dest=="Cwmbran"){ if(busDistNewport<0||dist<busDistNewport){busDistNewport=dist;busEtaNewport=eta;busDestN=dest;} }
        else { if(busDistBlaen<0||dist<busDistBlaen){busDistBlaen=dist;busEtaBlaen=eta;busDestB=dest;} }
      }
    }
  }
  http.end(); lastBus=millis();
}
void drawBus(){
  struct tm t; if(!getLocalTime(&t)) return;
  char hm[6]; strftime(hm,sizeof(hm),"%H:%M",&t);
  for(int y=0;y<240;y++){ uint8_t b=50+(y*110/240); tft.drawFastHLine(0,y,320,tft.color565(5,20+y/5,b)); }
  tft.fillCircle(30,250,75,tft.color565(18,110,38)); tft.fillCircle(290,250,80,tft.color565(22,125,42));
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(TFT_YELLOW); tft.drawString("X24 ST THOMAS CHURCH",160,6,4);
  tft.setTextColor(TFT_WHITE); tft.drawString(hm,160,36,6);
  // route line
  tft.fillRoundRect(25,92,270,10,5,TFT_DARKGREY);
  float frac=0.65; if(busDistNewport>0) frac=constrain(1.0-busDistNewport/18.0,0.05,0.95);
  tft.fillRoundRect(25,92,(int)(270*frac),10,5,TFT_GREEN);
  int bx=25+(int)(270*frac), by=97;
  tft.fillRoundRect(bx-24,by-34,48,36,7,TFT_ORANGE);
  tft.drawRoundRect(bx-24,by-34,48,36,7,TFT_WHITE);
  tft.fillRect(bx-18,by-28,36,13,tft.color565(170,220,255));
  tft.setTextColor(TFT_BLACK); tft.drawString("X24",bx,by-12,2);
  tft.fillCircle(bx-13,by+4,6,TFT_BLACK); tft.fillCircle(bx+13,by+4,6,TFT_BLACK);
  tft.setTextDatum(TL_DATUM); tft.setTextColor(TFT_CYAN); tft.drawString("Blaenavon",22,108,2);
  tft.setTextDatum(TR_DATUM); tft.drawString("Newport",298,108,2);
  tft.setTextDatum(TC_DATUM);
  char buf[64];
  if(busEtaNewport>0){ snprintf(buf,sizeof(buf),"To Newport: %d min",busEtaNewport); tft.setTextColor(TFT_GREEN); tft.drawString(buf,160,132,4); }
  else { tft.setTextColor(TFT_ORANGE); tft.drawString("To Newport: no live bus",160,132,4); }
  if(busEtaBlaen>0){ snprintf(buf,sizeof(buf),"To Blaenavon: %d min",busEtaBlaen); tft.setTextColor(TFT_WHITE); tft.drawString(buf,160,164,4); }
  else { tft.setTextColor(TFT_ORANGE); tft.drawString("To Blaenavon: no live bus",160,164,4); }
  if(!isnan(tempNow)){ snprintf(buf,sizeof(buf),"Talywain %.1f C  %s",tempNow,describe(wcode).c_str()); tft.setTextColor(TFT_YELLOW); tft.drawString(buf,160,198,2); }
  tft.setTextColor(TFT_CYAN); tft.drawString("Live Stagecoach X24",160,218,2);
}


String describe(int c){
  if(c==0) return "Clear sky"; if(c<=2) return "Partly cloudy"; if(c==3) return "Overcast";
  if(c==45||c==48) return "Foggy"; if(c>=51&&c<=57) return "Drizzle";
  if(c>=61&&c<=67) return "Rain"; if(c>=71&&c<=77) return "Snow";
  if(c>=80&&c<=82) return "Rain showers"; if(c>=95) return "Thunderstorm";
  return "Weather";
}
void fetchWeather(){
  if(WiFi.status()!=WL_CONNECTED) return;
  HTTPClient http; http.begin(WEATHER_URL); http.setTimeout(8000);
  if(http.GET()==200){
    JsonDocument doc;
    if(!deserializeJson(doc, http.getString())){
      tempNow=doc["current"]["temperature_2m"]; humidity=doc["current"]["relative_humidity_2m"];
      wind=doc["current"]["wind_speed_10m"]; wcode=doc["current"]["weather_code"];
      tMax=doc["daily"]["temperature_2m_max"][0]; tMin=doc["daily"]["temperature_2m_min"][0];
      rainChance=doc["daily"]["precipitation_probability_max"][0];
      String sr=doc["daily"]["sunrise"][0]|""; String ss=doc["daily"]["sunset"][0]|"";
      if(sr.length()>=16) sunriseStr=sr.substring(11,16);
      if(ss.length()>=16) sunsetStr=ss.substring(11,16);
    }
  }
  http.end(); lastWeather=millis();
}

void drawIcon(int cx,int cy,int c){
  // sun
  if(c==0||c==1||c==2){ tft.fillCircle(cx-16,cy-14,19,TFT_YELLOW); tft.fillCircle(cx-16,cy-14,14,TFT_ORANGE);
    for(int a=0;a<8;a++){ float r=a*PI/4; tft.drawLine(cx-16+cos(r)*23,cy-14+sin(r)*23,cx-16+cos(r)*32,cy-14+sin(r)*32,TFT_YELLOW);} }
  // cloud
  if(c>=1){ uint16_t col=(c>=61)?TFT_LIGHTGREY:TFT_WHITE;
    tft.fillCircle(cx-12,cy+8,16,col); tft.fillCircle(cx+8,cy+2,20,col); tft.fillCircle(cx+24,cy+10,14,col);
    tft.fillRect(cx-26,cy+6,62,14,col); }
  // rain
  if((c>=51&&c<=67)||(c>=80&&c<=82)||c>=95){ for(int i=-1;i<=1;i++) tft.drawLine(cx+i*16,cy+26,cx+i*16-5,cy+40,TFT_CYAN); }
  // snow
  if(c>=71&&c<=77){ for(int i=-1;i<=1;i++) tft.fillCircle(cx+i*16,cy+32,3,TFT_WHITE); }
  // lightning
  if(c>=95){ tft.fillTriangle(cx+2,cy+22,cx-8,cy+42,cx+4,cy+42,TFT_YELLOW); tft.fillTriangle(cx+4,cy+36,cx-4,cy+54,cx+10,cy+36,TFT_YELLOW); }
  // fog
  if(c==45||c==48){ for(int i=0;i<3;i++) tft.drawFastHLine(cx-28,cy+26+i*9,56,TFT_LIGHTGREY); }
}
void draw(){
  struct tm t; if(!getLocalTime(&t)) return;
  char hm[6]; strftime(hm,sizeof(hm),"%H:%M",&t);
  if(lastMin==hm && millis()-lastDraw<60000) return;
  lastMin=hm; lastDraw=millis();
  char date[32]; strftime(date,sizeof(date),"%a %d %b %Y",&t);
  for(int y=0;y<240;y++){ uint8_t b=40+ (y*120/240); tft.drawFastHLine(0,y,320,tft.color565(10,30+y/4,b)); }
  tft.fillCircle(30,245,70,tft.color565(20,120,40)); tft.fillCircle(160,255,90,tft.color565(15,100,35)); tft.fillCircle(295,245,75,tft.color565(25,135,45));
  tft.setTextDatum(TC_DATUM);
  tft.setTextColor(TFT_YELLOW); tft.drawString("TALYWAIN",160,8,4);
  tft.setTextColor(TFT_WHITE); tft.drawString(hm,160,42,7);
  tft.setTextColor(TFT_CYAN); tft.drawString(date,160,118,4);
  tft.drawFastHLine(20,152,280,TFT_DARKGREY);
  if(!isnan(tempNow)){
    char buf[64];
    snprintf(buf,sizeof(buf),"%.1f C  %s",tempNow,describe(wcode).c_str());
    tft.setTextColor(TFT_WHITE); drawIcon(52,182,wcode);
    tft.setTextDatum(TC_DATUM); tft.drawString(buf,185,164,4);
    snprintf(buf,sizeof(buf),"High %.0f  Low %.0f  Rain %d%%",tMax,tMin,rainChance);
    tft.setTextColor(TFT_YELLOW); tft.drawString(buf,160,198,2);
    snprintf(buf,sizeof(buf),"Sunrise %s  Sunset %s",sunriseStr.c_str(),sunsetStr.c_str());
    tft.drawString(buf,160,220,2);
  } else {
    tft.setTextColor(TFT_ORANGE); tft.drawString("Getting weather...",160,180,4);
  }
}
void setup(){
  Serial.begin(115200);
  tft.init(); tft.setRotation(1); tft.invertDisplay(true); tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(TFT_WHITE,TFT_BLACK);
  tft.drawString("Andrew's Weather Clock",160,90,4);
  tft.drawString("Connect phone Wi-Fi to",160,130,2);
  tft.drawString("Andrew-Weather-Clock",160,155,4);
  tft.drawString("then pick your home Wi-Fi",160,185,2);
  WiFiManager wm; wm.setConfigPortalTimeout(300);
  wm.autoConnect("Andrew-Weather-Clock");
  configTzTime("GMT0BST,M3.5.0/1,M10.5.0","pool.ntp.org","time.google.com");
  fetchWeather(); fetchBus(); fetchRain(); draw();
}
void loop(){
  if(millis()-lastWeather>15UL*60UL*1000UL) fetchWeather();
  if(millis()-lastBus>30000UL) fetchBus();
  if(millis()-lastRain>10UL*60UL*1000UL) fetchRain();
  bool busAlarm=(busEtaNewport>0 && busEtaNewport<=5 && busEtaNewport!=lastAlarmEta);
  if(busEtaNewport>5||busEtaNewport<0) lastAlarmEta=-1;
  if(busAlarm){
    for(int f=0;f<5;f++){
      drawBus();
      uint16_t bc=(f%2==0)?TFT_RED:TFT_YELLOW;
      for(int i=0;i<6;i++) tft.drawRect(i,i,320-2*i,240-2*i,bc);
      tft.setTextDatum(TC_DATUM);
      char ab[48]; snprintf(ab,sizeof(ab),"BUS IN %d MIN - LEAVE NOW",busEtaNewport);
      tft.fillRect(15,208,290,26,TFT_BLACK); tft.setTextColor(bc); tft.drawString(ab,160,214,2);
      delay(1000);
    }
    screen=1; lastSwap=millis(); lastAlarmEta=busEtaNewport;
  }
  if(millis()-lastSwap>30000UL){ lastSwap=millis(); screen=(screen+1)%2; lastMin=""; lastDraw=0;
    if(screen==1) drawBus(); else draw(); }
  if(screen==0) draw();
  delay(500);
}
