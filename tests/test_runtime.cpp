#include "../firmware/kortlinje_smart_clock/kortlinje_smart_clock.ino"
#include <cassert>
#include <iostream>
#include <set>
int main(){
  assert(runMapSelfTest().pass);
  assert(ambient::hour12(0)==12 && ambient::hour12(12)==12 && ambient::hour12(13)==1 && ambient::hour12(23)==11);
  // All 24 x 60 real clock displays fit the 42 x 9 matrix, including
  // no-leading-zero 12-hour values and correct AM/PM. Compare exact pixels.
  int oldPeak=0,newPeak=0;
  for(int hour=0;hour<24;hour++)for(int minute=0;minute<60;minute++) {
    fakeHour=hour; fakeMinute=minute; fakeTimeValid=true;
    char text[8]; snprintf(text,sizeof(text),"%d:%02d",ambient::hour12(hour),minute);
    clearLogicalDisplay(); drawTextCentered(String(text),1);
    int previousLit=0; for(bool px:logicalGrid) previousLit+=px;
    oldPeak=std::max(oldPeak,previousLit);
    renderClockScreen();
    assert(symbolState[SYMBOL_AM]==(hour<12) && symbolState[SYMBOL_PM]==(hour>=12));
    int width=clockFaceWidth(text);
    assert(width==(ambient::hour12(hour)>=10?38:29) && width<=GRID_WIDTH);
    bool expected[GRID_PIXELS]={};
    int x=(GRID_WIDTH-width)/2;
    for(const char *c=text;*c;++c){
      int w=clockFaceGlyphWidth(*c);
      for(int y=0;y<9;++y)for(int col=0;col<w;++col){
        assert(x+col>=0 && x+col<GRID_WIDTH);
        expected[y*GRID_WIDTH+x+col]=(clockFaceRow(*c,y)&(1U<<col))!=0;
      }
      x+=w+2;
    }
    assert(memcmp(expected,logicalGrid,sizeof(expected))==0);
    int lit=0;for(bool px:logicalGrid)lit+=px;
    newPeak=std::max(newPeak,lit);
    bool colonOn[GRID_PIXELS]; memcpy(colonOn,logicalGrid,sizeof(colonOn));
    int colonX=(GRID_WIDTH-width)/2+(ambient::hour12(hour)>=10?18:9);
    fakeSecond=1;renderClockScreen();
    int changed=0;
    for(int y=0;y<GRID_HEIGHT;++y)for(int cx=0;cx<GRID_WIDTH;++cx) {
      int idx=y*GRID_WIDTH+cx;
      bool colon=cx>=colonX && cx<colonX+2 && (y==2||y==3||y==5||y==6);
      assert(logicalGrid[idx]==(colonOn[idx] && !colon));
      changed+=logicalGrid[idx]!=colonOn[idx];
    }
    assert(changed==8);
    assert(symbolState[SYMBOL_AM]==(hour<12) && symbolState[SYMBOL_PM]==(hour>=12));
    fakeSecond=2;renderClockScreen();
    assert(memcmp(colonOn,logicalGrid,sizeof(colonOn))==0);
    fakeSecond=0;

  }
  assert(newPeak>oldPeak && newPeak<=150);
  assert(clockSecondChanged(1700000001,1700000000));
  assert(!clockSecondChanged(1700000001,1700000001));
  assert(!clockSecondChanged(999,998));
  fakeTimeValid=false; renderClockScreen();
  assert(!symbolState[SYMBOL_AM] && !symbolState[SYMBOL_PM]);
  assert(clockFaceWidth("--:--")==38);
  fakeTimeValid=true;
  std::cout<<"PASS: all 1440 times fit; even/odd/even-second colon changes exactly 8 pixels, stable digits/AM/PM; old/new peak clock pixels "<<oldPeak<<"/"<<newPeak<<"\n";
  // All nine weather icons render with exact rows, remain distinct and
  // never overlap right-aligned temperatures (including -9C and 99C).
  for(int icon=0;icon<9;++icon){
    int lit=0;
    for(int y=0;y<WEATHER_ICON_HEIGHT;++y){
      assert((WEATHER_ICON_BITS[icon][y]>>WEATHER_ICON_WIDTH)==0);
      for(int x=0;x<WEATHER_ICON_WIDTH;++x)if(WEATHER_ICON_BITS[icon][y]&(1U<<x))++lit;
    }
    assert(lit>0 && lit<=40);
    for(int other=0;other<icon;++other)
      assert(memcmp(WEATHER_ICON_BITS[icon],WEATHER_ICON_BITS[other],sizeof(WEATHER_ICON_BITS[0]))!=0);
    for(int temperature:{-9,25,99}){
      previewTestWeatherPage=0; previewTestIcon=icon; mockTemperature=temperature;
      renderDeveloperWeatherTest();
      for(int y=0;y<9;++y)for(int x=1;x<=WEATHER_ICON_WIDTH;++x)
        assert(getPixel(x,y)==((WEATHER_ICON_BITS[icon][y]&(1U<<(x-1)))!=0));
      int rightX=41-compactWidth(String(temperature)+"C");
      assert(rightX>1+WEATHER_ICON_WIDTH);
      for(int x=1+WEATHER_ICON_WIDTH;x<rightX;++x)
        for(int y=0;y<9;++y)assert(!getPixel(x,y));
    }
  }
  assert(normalizedIcon(65)==ICON_LIGHTNING);
  std::cout<<"PASS: all nine distinct 11x9 weather icons, correct lightning selection, temperature separation.\n";
  assert(ambient::inWindow(0,1380,420) && ambient::inWindow(1380,1380,420) && !ambient::inWindow(420,1380,420));
  assert(!ambient::inWindow(420,420,420));
  ambient::Cycle rollover;
  ambient::Durations d;
  uint32_t start=0xffffff00U;
  assert(rollover.update(true,start,d));
  assert(!rollover.update(true,start+119999U,d));
  assert(rollover.update(true,start+120000U,d) && rollover.stage==ambient::WEATHER);
  RemoteOverride rollRemote; rollRemote.active=true; rollRemote.mode=MODE_BUS; rollRemote.started=start; rollRemote.duration=60000;
  assert(rollRemote.effective(MODE_CLOCK,start+59999U)==MODE_BUS && rollRemote.effective(MODE_CLOCK,start+60000U)==MODE_AUTO);
  ambient::ShuffleBag bag;
  int previous=-1;
  for(int round=0;round<100;++round){
    std::set<int> visited;
    for(int i=0;i<5;++i){
      int pattern=bag.next([](){return esp_random();});
      assert(pattern!=previous); visited.insert(pattern); previous=pattern;
    }
    assert(visited.size()==5);
  }
  for(int pat=0;pat<ambient::PATTERN_COUNT;++pat){
    int maxLit=0;
    bool changed=false;
    for(uint32_t frame=0;frame<300;++frame){
      int lit=0;
      for(int y=0;y<GRID_HEIGHT;++y)for(int x=0;x<GRID_WIDTH;++x){
        bool value=ambient::pixel(ambient::Pattern(pat),x,y,frame);
        lit+=value;
        changed |= value!=ambient::pixel(ambient::Pattern(pat),x,y,0);
      }
      maxLit=std::max(maxLit,lit);
    }
    assert(changed && maxLit>0 && maxLit<=120);
    std::cout<<ambient::patternName(ambient::Pattern(pat))<<" peak "<<maxLit<<" of "<<GRID_PIXELS<<" pixels\n";
  }

  // All weather scenes retain motion without saturating the display.
  constexpr int hkoCodes[]={50,51,60,53,64,65,70,83,80};
  for(int i=0;i<ambient::WX_COUNT;++i) {
    ambient::WeatherScene scene=ambient::WX_CLOUD;
    assert(ambient::weatherSceneForHko(hkoCodes[i],scene) && scene==i);
    int peak=0; bool moving=false;
    for(uint32_t frame=0;frame<120;++frame){
      int lit=0;
      for(int y=0;y<GRID_HEIGHT;++y)for(int x=0;x<GRID_WIDTH;++x){
        bool value=ambient::weatherPixel(scene,x,y,frame,WEATHER_ICON_BITS);
        lit+=value;
        moving |= value!=ambient::weatherPixel(scene,x,y,0,WEATHER_ICON_BITS);
      }
      peak=std::max(peak,lit);
    }
    assert(peak>0 && peak<=120 && moving);
    std::cout<<"Weather animation "<<ambient::weatherSceneName(scene)<<" peak "<<peak<<" of "<<GRID_PIXELS<<" pixels\n";
  }
  ambient::WeatherMixBag mix;
  for(int group=0;group<100;++group) {
    int count=0;
    for(int i=0;i<10;++i) count+=mix.next([](){return esp_random();});
    assert(count==5);
  }
  // Moon animation must match the edited user bitmap and approved star
  // positions exactly; no extraneous lights, clipping or static icon changes.
  const char *approvedMoon[9]={
    "00001110000",
    "00111100000",
    "00111100000",
    "01111000000",
    "01111000000",
    "01111000000",
    "00111100000",
    "00111111100",
    "00001111000",
  };
  const int sx[4]={19,25,32,38},sy[4]={2,6,3,6};
  for(uint32_t frame=0;frame<120;++frame) {
    for(int y=0;y<GRID_HEIGHT;++y)for(int x=0;x<GRID_WIDTH;++x) {
      bool expected=x>=5 && x<16 && approvedMoon[y][x-5]=='1';
      for(int i=0;i<4;++i){
        const int dx=x-sx[i],dy=y-sy[i];
        expected |= (dx==0 && dy==0) ||
          ((frame/8+i*2)%7==2 && ((dx==0 && (dy==1 || dy==-1)) || (dy==0 && (dx==1 || dx==-1))));
      }
      assert(ambient::weatherPixel(ambient::WX_MOON,x,y,frame,WEATHER_ICON_BITS)==expected);
      assert(ambient::nightPixel(ambient::NIGHT_MOON,x,y,frame,WEATHER_ICON_BITS)==expected);
    }
  }
  std::cout<<"PASS: user moon bitmap and four reviewed stars match every day/night animation pixel across 120 frames.\n";
  // The night scheduler has its own wrap-safe two-stage timing and a
  // four-item bag, with no repeats within or across bags.
  ambient::NightCycle nc;
  uint32_t nstart=0xfffffff0U;
  assert(nc.update(true,nstart) && nc.active && !nc.pattern);
  assert(!nc.update(true,nstart+239999U));
  assert(nc.update(true,nstart+240000U) && nc.pattern);
  assert(!nc.update(true,nstart+263999U));
  assert(nc.update(true,nstart+264000U) && !nc.pattern);
  assert(!nc.update(false,nstart+264001U) && !nc.active);
  assert(nc.update(true,nstart+264002U) && !nc.pattern);
  assert(ambient::NIGHT_FRAME_MS==200 && ambient::DAY_FRAME_MS==100);
  ambient::NightBag nb;
  int nightPrevious=-1;
  for(int group=0;group<100;++group){
    std::set<int> seen;
    for(int i=0;i<ambient::NIGHT_COUNT;++i){
      int selected=nb.next([](){return esp_random();});
      assert(selected!=nightPrevious); seen.insert(selected);nightPrevious=selected;
    }
    assert(seen.size()==ambient::NIGHT_COUNT);
  }
  for(int i=0;i<ambient::NIGHT_COUNT;++i) {
    auto pat=ambient::NightPattern(i);
    int peak=0; bool moving=false;
    for(uint32_t frame=0;frame<ambient::NIGHT_PATTERN_MS/ambient::NIGHT_FRAME_MS;++frame){
      int lit=0;
      for(int y=0;y<GRID_HEIGHT;++y)for(int x=0;x<GRID_WIDTH;++x){
        bool value=ambient::nightPixel(pat,x,y,frame,WEATHER_ICON_BITS);
        lit+=value; moving |= value!=ambient::nightPixel(pat,x,y,0,WEATHER_ICON_BITS);
      }
      peak=std::max(peak,lit);
    }
    assert(peak>0 && peak<=60 && moving);
    std::cout<<"Night "<<ambient::nightPatternName(pat)<<" peak "<<peak<<" of "<<GRID_PIXELS<<" pixels\n";
  }
  std::cout<<"PASS: night 240s clock/24s animation rollover, 5 FPS, four calm scenes, nonrepeating night shuffle.\n";
  v13DataMutex=xSemaphoreCreateMutex();
  weatherState.currentValid=true; weatherState.hkoIconCode=65; weatherState.currentLastSuccessMs=millis();
  int responsiveCount=0;
  for(int i=0;i<10;++i) {
    selectAmbientPattern(millis());
    if(v144WeatherAnimation){++responsiveCount; assert(v144Scene==ambient::WX_THUNDER);}
  }
  assert(responsiveCount==5);
  auto oldPos=v144Mix.pos;
  weatherState.hkoIconCode=999; selectAmbientPattern(millis());
  assert(!v144WeatherAnimation && v144Mix.pos==oldPos);
  weatherState.hkoIconCode=50;
  selectAmbientPattern(uint32_t(millis())+WEATHER_FRESH_MS+1);
  assert(!v144WeatherAnimation && v144Mix.pos==oldPos);
  weatherState.currentValid=false; selectAmbientPattern(millis());
  assert(!v144WeatherAnimation && v144Mix.pos==oldPos);
  std::cout<<"PASS: 100 bags of exact 50/50 weather mix, runtime fresh thunder selection, unknown/stale/unavailable fallbacks.\n";

  // synthetic feed configuration, fully populated cache, no-bus/error policy,
  // alphanumeric route renderer and earliest departure per route.
  static_assert(BUS_ENDPOINT_COUNT==3, "Three configured routes");
  static_assert(BUS_CANDIDATE_CAPACITY==9, "Three cached arrivals per route");
  assert(busEndpointCount==0 && !strcmp(busPhysicalLabel(),"SET BUS"));
  assert(!busShouldPoll());
  preferences.putString("busfeeds","99X,900001;45X,900001;123X,900001");
  loadBusRoutesAtBoot();
  assert(!strcmp(busEndpoints[0].route,"99X"));
  assert(!strcmp(busEndpoints[1].route,"45X"));
  assert(!strcmp(busEndpoints[2].route,"123X"));
  assert(!strcmp(busPhysicalLabel(),"WAIT"));
  assert(!pollBusEndpoint(BUS_ENDPOINT_COUNT));
  time_t nowTime=time(nullptr);
  for (uint8_t i=0;i<BUS_ENDPOINT_COUNT;i++) {
    BusEndpoint &ep=busEndpoints[i];
    assert(!strcmp(ep.stop,"900001"));
    ep.count=BUS_ARRIVALS_PER_ENDPOINT;
    ep.healthy=true; ep.everSuccess=true; ep.lastAttemptMs=ep.lastSuccessMs=millis();
    for (uint8_t j=0;j<ep.count;j++) {
      Arrival &a=ep.arrivals[j];
      strlcpy(a.route,ep.route,sizeof(a.route)); strlcpy(a.stop,ep.stop,sizeof(a.stop));
      strlcpy(a.destination,"TEST",sizeof(a.destination));
      a.direction='O'; a.endpointIndex=i; a.eta=nowTime+60*(i+1)+180*j;
    }
  }
  refreshBusList();
  assert(busRawArrivalCount==9 && busSelectorArrivalCount==9 && busSameRouteLaterCount==6);
  assert(displayArrivalCount==3);
  for (uint8_t i=0;i<displayArrivalCount;i++) {
    assert(!strcmp(displayArrivals[i].route,busEndpoints[i].route));
    assert(displayArrivals[i].eta==nowTime+60*(i+1));
  }
  // 45X can be rendered even while live service is unverified.
  busCarouselIndex=1; renderLiveBus(); assert(activeSource=="LIVE BUS");
  uint8_t glyph[5]; auto glyphWidth=compactGlyph('A',glyph);
  assert(glyphWidth>0 && glyph[0]!=0);
  // A missing 45X feed cannot suppress valid 2/123X.
  busEndpoints[1].healthy=false; busEndpoints[1].everSuccess=false;
  refreshBusList();
  assert(displayArrivalCount==2 && !strcmp(displayArrivals[0].route,"99X") && !strcmp(displayArrivals[1].route,"123X"));
  for (BusEndpoint &ep:busEndpoints) ep.count=0;
  refreshBusList(); assert(displayArrivalCount==0 && !strcmp(busPhysicalLabel(),"BUS --"));
  busEndpoints[1].healthy=busEndpoints[1].everSuccess=true;
  busEndpoints[1].lastSuccessMs=millis();
  assert(!strcmp(busPhysicalLabel(),"NO BUS"));
  for(BusEndpoint &ep:busEndpoints) {
    ep.count=0; ep.healthy=false; ep.everSuccess=false; ep.lastAttemptMs=ep.lastSuccessMs=0;
  }
  std::cout<<"PASS: exact three feeds, nine-entry cache, first arrival per route, 45X rendering, unavailable 45X with other arrivals, WAIT/NO BUS/BUS --.\n";
  displayMode="AUTO"; morningBusEnabled=true; morningBusStart="08:00"; morningBusEnd="10:00";
  brightness=4; nightBrightness=1; preferences.putUInt("ambpat",8); loadV13Config();
  assert(v13Config.durations.patternSeconds==12 && preferences.getUInt("ambpat")==8);
  fakeHour=12; fakeMinute=0;
  renderV13Screen(); assert(v13Runtime.screen==SCREEN_CLOCK); assert(symbolState[SYMBOL_PM] && !symbolState[SYMBOL_AM]);
  fakeNow+=120000; weatherState.currentValid=true; weatherState.currentLastSuccessMs=fakeNow; weatherState.temperatureC=25; weatherState.humidityPercent=78; weatherState.hkoIconCode=50;
  renderV13Screen(); assert(v13Runtime.screen==SCREEN_WEATHER && weatherCarouselIndex==0 && !symbolState[SYMBOL_PM]);
  fakeNow+=5000; renderV13Screen(); assert(weatherCarouselIndex==1);
  bool goodHumidity[GRID_PIXELS]; memcpy(goodHumidity,logicalGrid,sizeof(goodHumidity));
  clearLogicalDisplay(); drawCompact(1,1,"RH"); drawCompact(41-compactWidth("78%"),1,"78%");
  assert(memcmp(goodHumidity,logicalGrid,sizeof(goodHumidity))==0);
  weatherState.humidityPercent=-1; renderV13Screen();
  bool missingHumidity[GRID_PIXELS]; memcpy(missingHumidity,logicalGrid,sizeof(missingHumidity));
  clearLogicalDisplay(); drawCompact(1,1,"RH"); drawCompact(41-compactWidth("--%"),1,"--%");
  assert(memcmp(missingHumidity,logicalGrid,sizeof(missingHumidity))==0);
  weatherState.humidityPercent=78;
  fakeNow+=5000; renderV13Screen(); assert(v13Runtime.screen==SCREEN_CLOCK);
  fakeNow+=120000; renderV13Screen(); assert(v13Runtime.screen==SCREEN_ANIMATION && v13Runtime.effectiveBrightness==4);
  
  // Active animations must inherit a temporary clock brightness, for both kinds.
  assert(currentBrightnessCommand()==0x8c);
  for(bool responsive:{true,false}) {
    v144WeatherAnimation=responsive;
    v14BrightnessOverride=6; renderV13Screen();
    assert(v13Runtime.screen==SCREEN_ANIMATION && v13EffectiveBrightness()==6 && currentBrightnessCommand()==0x8e);
    v14BrightnessOverride=-1; renderV13Screen();
    assert(v13Runtime.screen==SCREEN_ANIMATION && v13EffectiveBrightness()==4);
  }
  fakeNow+=12000; renderV13Screen(); assert(v13Runtime.screen==SCREEN_CLOCK); assert(v13Runtime.effectiveBrightness==4);
  std::cout<<"PASS: weather and abstract animations follow normal and temporary brightness.\n";
  fakeHour=23; renderV13Screen(); assert(v13Runtime.screen==SCREEN_CLOCK && v13Runtime.effectiveBrightness==1 && symbolState[SYMBOL_SNZ]);
  fakeHour=0; renderV13Screen(); assert(symbolState[SYMBOL_AM] && !symbolState[SYMBOL_PM]);
  fakeHour=8; fakeMinute=15; renderV13Screen(); assert(v13Runtime.screen==SCREEN_BUS && busShouldPoll());
  fakeHour=11; fakeMinute=0; renderV13Screen(); assert(v13Runtime.screen==SCREEN_CLOCK && !busShouldPoll());
  server.args={{"action","BUS"},{"duration","60"}}; handleControlAction(); assert(server.lastStatus==303 && v13Runtime.screen==SCREEN_BUS && busShouldPoll());
  fakeNow+=59999; renderV13Screen(); assert(v13Runtime.screen==SCREEN_BUS);
  fakeNow+=1; renderV13Screen(); assert(v13Runtime.screen==SCREEN_CLOCK && !busShouldPoll());
  server.args={{"action","WEATHER"},{"duration","300"}}; handleControlAction(); assert(v13Runtime.screen==SCREEN_WEATHER);
  fakeNow+=300000; renderV13Screen(); assert(v13Runtime.screen==SCREEN_CLOCK);
  server.args={{"action","SENSOR"},{"duration","0"}}; handleControlAction(); assert(v13Runtime.screen==SCREEN_SENSOR);
  fakeNow+=600000; renderV13Screen(); assert(v13Runtime.screen==SCREEN_SENSOR);
  server.args={{"action","AUTO"},{"duration","60"}}; handleControlAction(); assert(v13Runtime.screen==SCREEN_CLOCK);
  server.args={{"action","brightness"},{"level","6"}}; handleControlAction(); assert(v13Runtime.effectiveBrightness==6);
  fakeHour=23; renderV13Screen(); assert(v13Runtime.effectiveBrightness==1 && v14BrightnessOverride==-1);
  server.args={{"action","off"}}; handleControlAction(); assert(v14DisplayOff);
  for(bool x:logicalGrid)assert(!x);
  for(bool x:symbolState)assert(!x);
  server.args={{"action","on"}}; handleControlAction(); assert(!v14DisplayOff && symbolState[SYMBOL_SNZ]);
  staticDiagActive=true; rawDiagTarget=9;
  server.args={{"action","CLOCK"},{"duration","60"}};handleControlAction(); assert(!staticDiagActive && rawDiagTarget==0);
  server.args={{"clock","5"},{"weather","12"},{"pattern","3"}};handleSaveAmbient();
  assert(server.lastStatus==303 && server.lastLocation=="/?page=schedule" && v13Config.durations.clockSeconds==5 && v13Config.durations.weatherSeconds==12 && v13Config.durations.patternSeconds==3);
  loadV13Config(); assert(v13Config.durations.patternSeconds==3 && preferences.getUInt("ambpat")==8 && preferences.getUInt("ambpat2")==3);
  server.args={{"clock","0"},{"weather","12"},{"pattern","3"}};handleSaveAmbient();assert(server.lastStatus==400 && v13Config.durations.clockSeconds==5);
  server.args={{"action","brightness"},{"level","9"}};handleControlAction();assert(server.lastStatus==400);
  // Scheduled night wins an overlapping Auto commute.
  resetRemoteForSettings(); preferences.putString("nightst","23:00"); preferences.putString("nightend","08:30");loadV13Config();fakeHour=8;fakeMinute=15;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_CLOCK && v13Runtime.reason==REASON_AUTO_NIGHT);

  // Check the actual HTML generated by the firmware, not a standalone mock.
  auto has=[&](const char *needle){return strstr(server.lastBody.c_str(),needle)!=nullptr;};
  server.args={}; handleRoot();
  assert(server.lastStatus==200 && has("Quick mode") && has("Current display") && has("Display snapshot") && has("Temporary brightness") && has("value='BUS'"));
  assert(has("href='/?page=schedule'") && has("href='/?page=settings'") && has("href='/?page=tools'"));
  assert(!has("name='password'") && !has("Raw mapper"));
  server.args={{"page","schedule"}}; handleRoot();
  assert(server.lastStatus==200 && has("action='/save-auto'") && has("action='/save-night'") && has("action='/save-ambient'") && has("Citybus routes") && has("24 s of calm animation"));
  assert(!has("Quick mode") && has("Weather-responsive 50% / abstract 50%"));
  server.args={{"page","settings"}}; handleRoot();
  assert(server.lastStatus==200 && has("action='/save-display'") && has("action='/save-wifi'") && has("name='password'"));
  server.args={{"page","tools"}}; handleRoot();
  assert(server.lastStatus==200 && has("href='/preview'") && has("href='/test'") && !has("href='/mapper'") && has("href='/live'") && has("href='/update'") && has("href='/live.json'") && has("action='/resume-live'"));
  server.args={}; handleControlPage(); assert(server.lastStatus==200 && has("Quick mode"));
  fakeHour=11; fakeMinute=0; renderV13Screen();
  holdDiagnosticPreview(); server.args={{"action","weather-animation"},{"icon","5"}};handlePreviewAction();
  assert(server.lastStatus==303 && server.lastLocation=="/preview" && previewMode==PREVIEW_WEATHER_ANIMATION && previewLive && activeSource=="PREVIEW WEATHER ANIMATION");
  assert(v13EffectiveBrightness()==4 && currentBrightnessCommand()==0x8c);
  fakeNow+=11999;checkDiagnosticHoldTimeout();assert(v13DiagnosticsHeld);
  fakeNow+=1;checkDiagnosticHoldTimeout();assert(!v13DiagnosticsHeld && !previewLive);
  std::cout<<"PASS: 12s migration and persistence, real four-tab HTML and legacy control page, 12s weather preview/hold expiry.\n";
  // Real runtime: night cycle starts with clock, lasts 240 s, animates for
  // exactly 24 s, uses dim level and preserves Zz every 200 ms redraw.
  resetRemoteForSettings();
  preferences.putString("nightst","23:00"); preferences.putString("nightend","07:00");
  loadV13Config(); fakeHour=23;fakeMinute=0;fakeSecond=0;
  renderV13Screen();
  assert(v146NightCycle.active && !v146NightCycle.pattern && !v14Cycle.active);
  assert(v13Runtime.screen==SCREEN_CLOCK && v13Runtime.effectiveBrightness==1 && symbolState[SYMBOL_SNZ]);
  bool nightOn[GRID_PIXELS];memcpy(nightOn,logicalGrid,sizeof(nightOn));
  fakeSecond=1;renderV13Screen();
  int difference=0;for(int i=0;i<GRID_PIXELS;++i) difference+=(logicalGrid[i]!=nightOn[i]);
  assert(difference==8 && symbolState[SYMBOL_SNZ] && symbolState[SYMBOL_PM]);
  uint8_t priorMix=v144Mix.pos, priorBag=v14Bag.pos;
  uint32_t nightStart=v146NightCycle.started;
  fakeNow=nightStart+239999;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_CLOCK);
  fakeNow=nightStart+240000;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_ANIMATION && v146NightCycle.pattern && !v14Cycle.active);
  assert(animationFrameIntervalMs()==200 && v13Runtime.effectiveBrightness==1 && currentBrightnessCommand()==0x89);
  for(int p=0;p<ambient::NIGHT_COUNT;++p){
    v146NightPattern=ambient::NightPattern(p);
    for(uint32_t frame:{0U,1U,10U,119U}){
      fakeNow=nightStart+240000+frame*200;
      renderV14AnimationFrame();
      for(int y=0;y<GRID_HEIGHT;++y)for(int x=0;x<GRID_WIDTH;++x)
        assert(getPixel(x,y)==ambient::nightPixel(v146NightPattern,x,y,frame,WEATHER_ICON_BITS));
      assert(symbolState[SYMBOL_SNZ] && !symbolState[SYMBOL_AM] && !symbolState[SYMBOL_PM]);
    }
  }
  fakeNow=nightStart+263999;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_ANIMATION);
  fakeNow=nightStart+264000;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_CLOCK && !v146NightCycle.pattern && symbolState[SYMBOL_SNZ]);
  assert(v144Mix.pos==priorMix && v14Bag.pos==priorBag);
  // Leaving night mid-animation must immediately return to commute or day.
  fakeNow+=240000;renderV13Screen();assert(v146NightCycle.pattern);
  fakeHour=8;fakeMinute=15;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_BUS && !v146NightCycle.active && !v14Cycle.active);
  fakeHour=11;fakeMinute=0;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_CLOCK && v14Cycle.active && !v146NightCycle.active);
  assert(animationFrameIntervalMs()==100 && v13Runtime.effectiveBrightness==4);
  // Manual Night should behave the same, with a 5-minute override long enough
  // to show its first animation; then return to normal Auto.
  server.args={{"action","NIGHT"},{"duration","300"}};handleControlAction();
  assert(v146NightCycle.active && v13Runtime.screen==SCREEN_CLOCK && v13Runtime.effectiveBrightness==1);
  fakeNow+=240000;renderV13Screen();assert(v13Runtime.screen==SCREEN_ANIMATION && v146NightCycle.pattern);
  fakeNow+=24000;renderV13Screen();assert(v13Runtime.screen==SCREEN_CLOCK);
  fakeNow+=36000;renderV13Screen();assert(!v146NightCycle.active && v14Cycle.active && v13Runtime.effectiveBrightness==4);
  server.args={{"action","NIGHT"},{"duration","0"}};handleControlAction();
  fakeNow+=240000;renderV13Screen();assert(v13Runtime.screen==SCREEN_ANIMATION);
  server.args={{"action","off"}};handleControlAction();
  assert(v14DisplayOff && !v146NightCycle.active);
  server.args={{"action","on"}};handleControlAction();
  assert(!v14DisplayOff && v146NightCycle.active && !v146NightCycle.pattern && v13Runtime.screen==SCREEN_CLOCK);
  assert(v13Runtime.effectiveBrightness==1);
  std::cout<<"PASS: night clock blink, exact night frame selection and level, persistent Zz, commute/day transition, manual Night/expiry, power toggle, daytime bags unaffected.\n";

  // New saved display defaults replace only the old brightness keys.
  preferences.putString("ssid","saved-test-wifi");
  preferences.putString("pass","test-only");
  preferences.putString("mode","AUTO");
  preferences.putBool("busen",true);preferences.putString("busstart","08:00");
  preferences.putString("busend","10:00");
  preferences.putInt("bright",7); preferences.putInt("nightbr",4);
  loadSettings();loadV13Config();resetRemoteForSettings();
  assert(brightness==6 && nightBrightness==2 && lateNightBrightness==1 && reduceDisplayWrites);
  assert(wifiSSID=="saved-test-wifi" && wifiPassword=="test-only" && morningBusStart=="08:00");
  assert(preferences.getInt("bright")==7 && preferences.getInt("nightbr")==4);
  fakeTimeValid=true; fakeHour=22;fakeMinute=59;renderV13Screen();
  assert(v13Runtime.effectiveBrightness==6 && !v148LateNight);
  fakeHour=23;fakeMinute=0;renderV13Screen();
  assert(v13Runtime.effectiveBrightness==2 && !v148LateNight);
  fakeHour=0;fakeMinute=59;renderV13Screen();
  assert(v13Runtime.effectiveBrightness==2 && !v148LateNight);
  v14BrightnessOverride=5;
  fakeHour=1;fakeMinute=0;renderV13Screen();
  assert(v148LateNight && v13Runtime.effectiveBrightness==1 && v14BrightnessOverride==-1);
  fakeNow+=240000;renderV13Screen();
  assert(v13Runtime.screen==SCREEN_ANIMATION && currentBrightnessCommand()==0x89);
  fakeHour=6;fakeMinute=59;renderV13Screen();
  assert(v148LateNight && v13Runtime.effectiveBrightness==1);
  fakeHour=7;fakeMinute=0;renderV13Screen();
  assert(!v148LateNight && v13Runtime.effectiveBrightness==6);
  fakeHour=12;server.args={{"action","NIGHT"},{"duration","300"}};handleControlAction();
  assert(!v148LateNight && v13Runtime.effectiveBrightness==2);
  resetRemoteForSettings();
  preferences.putString("nightst","22:00");preferences.putString("nightend","23:30");
  loadV13Config();fakeHour=23;renderV13Screen();
  assert(!v148LateNight && v13Runtime.effectiveBrightness==2);
  preferences.putString("nightst","02:00");preferences.putString("nightend","07:00");
  loadV13Config();fakeHour=3;renderV13Screen();
  assert(v148LateNight && v13Runtime.effectiveBrightness==1);
  preferences.putString("nightst","23:00");preferences.putString("nightend","07:00");loadV13Config();
  server.args={{"mode","AUTO"},{"brightness","5"},{"nightBrightness","3"},{"lateNightBrightness","2"}};
  handleSaveDisplay();assert(server.lastStatus==303 && !reduceDisplayWrites);
  loadSettings();assert(brightness==5 && nightBrightness==3 && lateNightBrightness==2 && !reduceDisplayWrites);
  server.args["brightness"]="8";handleSaveDisplay();assert(server.lastStatus==400 && brightness==5);
  server.args={{"mode","AUTO"},{"brightness","6"},{"nightBrightness","2"},{"lateNightBrightness","1"},{"reduceWrites","on"}};
  handleSaveDisplay();loadSettings();assert(reduceDisplayWrites && brightness==6 && nightBrightness==2 && lateNightBrightness==1);
  assert(preferences.getInt("bright")==7 && preferences.getInt("nightbr")==4);
  std::cout<<"PASS: brightness migration, exact 23:00/01:00/07:00 boundaries, manual Night, shifted night windows, night animation and validated persisted settings.\n";

  // Route changes take effect only on a clean boot; no shared cache mutation
  // while the worker may be fetching the previous endpoint.
  BusRouteEntry entries[BUS_ENDPOINT_COUNT]={};uint8_t n=0;
  assert(parseBusConfig(DEFAULT_BUS_CONFIG,entries,n) && n==0);
  assert(parseBusConfig(" 8x ,900001",entries,n) && n==1 && !strcmp(entries[0].route,"8X"));
  for(const char *bad:{"2,900001;","2,900001;2,900002","4A,12345","4A,12345x","../2,900001","AB,900001","123456,900001","1,900001;2,900001;3,900001;4,900001"})
    assert(!parseBusConfig(bad,entries,n));
  loadBusRoutesAtBoot();assert(busEndpointCount==3 && !strcmp(busEndpoints[0].route,"99X"));
  int beforeRestarts=ESP.restarts;
  server.args={{"route0","2"},{"stop0","900001"},{"route1","2"},{"stop1","900002"}};
  handleSaveBusRoutes();assert(server.lastStatus==400 && ESP.restarts==beforeRestarts && preferences.getString("busfeeds","")=="99X,900001;45X,900001;123X,900001");
  server.args={{"route0","8x"},{"stop0","900001"},{"route1",""},{"stop1","900001"},{"route2","123X"},{"stop2","900003"}};
  handleSaveBusRoutes();assert(server.lastStatus==200 && ESP.restarts==beforeRestarts+1 && preferences.getString("busfeeds","")=="8X,900001;123X,900003");
  assert(busEndpointCount==3 && !strcmp(busEndpoints[0].route,"99X"));
  loadBusRoutesAtBoot();
  assert(busEndpointCount==2 && !strcmp(busEndpoints[0].route,"8X") && !strcmp(busEndpoints[1].stop,"900003"));
  assert(displayArrivalCount==0 && busRawArrivalCount==0 && !strcmp(busPhysicalLabel(),"WAIT"));
  assert(!pollBusEndpoint(2));
  for(uint8_t i=0;i<2;i++){
    busEndpoints[i].healthy=busEndpoints[i].everSuccess=true;
    busEndpoints[i].lastAttemptMs=busEndpoints[i].lastSuccessMs=millis();
  }
  assert(!strcmp(busPhysicalLabel(),"NO BUS"));
  busEndpoints[1].healthy=false;assert(!strcmp(busPhysicalLabel(),"BUS --"));
  server.args={{"page","schedule"}};handleRoot();
  assert(has("action='/save-bus-routes'") && has("name='route0'") && has("value='8X'") && has("value='900003'") && has("name='route2' maxlength='5' value=''"));
  preferences.putString("busfeeds","bad");
  loadBusRoutesAtBoot();assert(busEndpointCount==0 && !strcmp(busPhysicalLabel(),"SET BUS"));
  assert(compactWidth("WWWW1")+compactWidth("99M")<=GRID_WIDTH-1);
  std::cout<<"PASS: route validation, duplicate rejection, NVS save and reboot, active feed counts, healthy empty/unavailable logic, corrupt-config fallback and actual Schedule form.\n";

  // Reduced writes must not suppress changed pixels, brightness changes,
  // keepalive, raw engineering diagnostics, or continuous-refresh fallback.
  fakeHour=12;fakeMinute=0;fakeSecond=0;
  resetRemoteForSettings();resumeOutput();renderV13Screen();
  reduceDisplayWrites=true;normalFrameSent=false;fakeDigitalWrites=0;
  refreshDisplay();assert(fakeDigitalWrites>0 && normalFrameSent);
  fakeDigitalWrites=0;refreshDisplay();assert(fakeDigitalWrites==0);
  fakeNow+=249;refreshDisplay();assert(fakeDigitalWrites==0);
  fakeNow+=1;refreshDisplay();assert(fakeDigitalWrites>0);
  fakeDigitalWrites=0;frameU2[0]^=1;refreshDisplay();assert(fakeDigitalWrites>0);
  fakeDigitalWrites=0;v13Runtime.effectiveBrightness=3;refreshDisplay();assert(fakeDigitalWrites>0);
  fakeDigitalWrites=0;reduceDisplayWrites=false;refreshDisplay();assert(fakeDigitalWrites>0);
  fakeDigitalWrites=0;refreshDisplay();assert(fakeDigitalWrites>0);
  reduceDisplayWrites=true;rawDiagnosticFrame(U2,true);assert(!normalFrameSent);
  fakeDigitalWrites=0;refreshDisplay();assert(fakeDigitalWrites>0);
  fakeDigitalWrites=0;refreshDisplay();assert(fakeDigitalWrites==0);
  std::cout<<"PASS: unchanged frames skipped, 250 ms keepalive, changed U2/brightness sent immediately, continuous fallback and diagnostic cache invalidation.\n";


  server.args={{"route0",""},{"route1",""},{"route2",""}};
  handleSaveBusRoutes();assert(server.lastStatus==200 && preferences.getString("busfeeds","")=="-");
  loadBusRoutesAtBoot();loadV13Config();
  assert(busEndpointCount==0 && !v13Config.commuteEnabled && !busShouldPoll());
  assert(!strcmp(busPhysicalLabel(),"SET BUS") && !strcmp(busDataState(),"not_configured"));
  preferences.vals.clear();
  loadSettings();loadBusRoutesAtBoot();loadV13Config();
  assert(!wifiSSID.length() && !wifiPassword.length() && morningBusEnabled==false && busEndpointCount==0);
  assert(initialiseDeviceCredentials() && adminPassword.length()==32 && setupAPPassword.length()==32 && adminPassword!=setupAPPassword);
  String oldAdmin=adminPassword,oldAP=setupAPPassword;
  assert(initialiseDeviceCredentials() && adminPassword==oldAdmin && setupAPPassword==oldAP);
  server.authOK=false;assert(!adminAuthenticated() && server.lastStatus==401);
  server.authOK=true;assert(adminAuthenticated());
  server.host="ikea-clock.local";server.origin="http://ikea-clock.local";assert(requestAllowed(true));
  server.origin="http://unrelated.invalid";assert(!requestAllowed(true) && server.lastStatus==403);
  server.origin="";server.host="unrelated.invalid";assert(!requestAllowed(true));
  server.host="192.168.1.2";assert(requestAllowed(true));
  startWebServer();assert(server.handlers.count({"/live.json",HTTP_GET}) && server.handlers.count({"/save-wifi",HTTP_POST}));
  server.authOK=false;server.lastStatus=0;server.handlers[{"/live.json",HTTP_GET}]();assert(server.lastStatus==401);
  server.authOK=true;server.host="ikea-clock.local";server.origin="http://unrelated.invalid";server.args={{"ssid","new-network"}};
  server.handlers[{"/save-wifi",HTTP_POST}]();assert(server.lastStatus==403 && !wifiSSID.length());
  // No upload data may reach Update for invalid auth or unrelated origins.
  server.host="ikea-clock.local";server.origin="http://ikea-clock.local";
  server.authOK=false;server.upload().status=UPLOAD_FILE_START;
  int beforeBegin=Update.begins,beforeWrite=Update.writes,beforeRestart=ESP.restarts;
  handleFirmwareUpload();server.upload().status=UPLOAD_FILE_WRITE;handleFirmwareUpload();
  assert(Update.begins==beforeBegin && Update.writes==beforeWrite && !otaUploadAccepted);
  server.authOK=true;server.origin="http://unrelated.invalid";
  server.upload().status=UPLOAD_FILE_START;handleFirmwareUpload();
  assert(Update.begins==beforeBegin && !otaUploadAccepted);
  server.origin="http://ikea-clock.local";handleUpdateComplete();assert(server.lastStatus==400 && ESP.restarts==beforeRestart);
  server.upload().status=UPLOAD_FILE_START;handleFirmwareUpload();assert(otaUploadAccepted && Update.begins==beforeBegin+1);
  server.upload().status=UPLOAD_FILE_WRITE;server.upload().currentSize=2048;handleFirmwareUpload();assert(Update.writes==beforeWrite+1);
  server.upload().status=UPLOAD_FILE_END;server.upload().totalSize=2048;handleFirmwareUpload();assert(otaUploadSucceeded);
  handleUpdateComplete();assert(server.lastStatus==200 && ESP.restarts==beforeRestart+1 && !otaUploadSucceeded);
  // Incomplete upload may not claim success on a subsequent POST.
  handleUpdateComplete();assert(server.lastStatus==400 && ESP.restarts==beforeRestart+1);
  std::cout<<"PASS: OTA unauthorized/cross-origin body ignored; incomplete transaction rejected; complete authenticated mock accepted.\n";
  std::cout<<"PASS: blank public installation, per-device persisted codes, protected dashboard and cross-origin rejection.\n";

  server.args={{"action","all"}};handleTestAction();
  assert(server.lastStatus==303 && v13DiagnosticsHeld && currentBrightnessCommand()==0x88);
  for(bool px:logicalGrid)assert(px);
  fakeNow+=10000;checkDiagnosticHoldTimeout();assert(!v13DiagnosticsHeld);
  server.args={{"action","rawswap"}};handleTestAction();assert(server.lastStatus==400);
  std::cout<<"PASS: basic public display diagnostics at minimum brightness, automatic exit and legacy raw action rejection.\n";
  // Unsynchronized time cannot start an ambient sequence.
  fakeTimeValid=false; renderV13Screen();assert(v13Runtime.screen==SCREEN_CLOCK && !v14Cycle.active && !v146NightCycle.active && !symbolState[SYMBOL_AM] && !symbolState[SYMBOL_PM]);
  std::cout<<"PASS: map self-test, 12-hour conversion, rollover, 100 shuffled bags, pattern movement/density, runtime rotation, weather, indicators, commute/night priority, overrides, expiry, brightness, blanking, settings, diagnostic exit.\n";
}
