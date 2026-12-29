#pragma once
#include <stdint.h>

namespace ambient {
enum Stage : uint8_t { CLOCK_A, WEATHER, CLOCK_B, PATTERN };
enum Pattern : uint8_t { WAVE, STARS, RAIN, SCANNER, CHECKER, PATTERN_COUNT };
struct Durations {
  uint16_t clockSeconds = 120, weatherSeconds = 10, patternSeconds = 12;
  uint32_t ms(Stage s) const {
    return 1000UL * (s == WEATHER ? weatherSeconds : s == PATTERN ? patternSeconds : clockSeconds);
  }
};
inline bool inWindow(int minute, int start, int end) {
  return start != end && (start < end ? minute >= start && minute < end
                                      : minute >= start || minute < end);
}
struct Cycle {
  bool active = false;
  Stage stage = CLOCK_A;
  uint32_t started = 0;
  void reset() { active = false; stage = CLOCK_A; }
  // Restart from clock after commute/night/manual; wrap-safe monotonic timing.
  bool update(bool eligible, uint32_t now, const Durations &d) {
    if (!eligible) { reset(); return false; }
    if (!active) { active = true; started = now; stage = CLOCK_A; return true; }
    if (uint32_t(now - started) < d.ms(stage)) return false;
    // Do not catch up by rapidly flashing through missed phases after a stall.
    stage = Stage((uint8_t(stage) + 1) % 4);
    started = now;
    return true;
  }
};
struct ShuffleBag {
  uint8_t bag[PATTERN_COUNT] = {};
  uint8_t pos = PATTERN_COUNT, previous = PATTERN_COUNT;
  template <typename Rng> Pattern next(Rng rng) {
    if (pos == PATTERN_COUNT) {
      for (uint8_t i = 0; i < PATTERN_COUNT; ++i) bag[i] = i;
      for (int i = PATTERN_COUNT - 1; i > 0; --i) {
        uint8_t j = rng() % (i + 1), tmp = bag[i];
        bag[i] = bag[j]; bag[j] = tmp;
      }
      if (bag[0] == previous) {
        uint8_t tmp = bag[0]; bag[0] = bag[1]; bag[1] = tmp;
      }
      pos = 0;
    }
    previous = bag[pos++];
    return Pattern(previous);
  }
};
inline const char *patternName(Pattern p) {
  switch(p) {
    case WAVE: return "Wave";
    case STARS: return "Stars";
    case RAIN: return "Rain";
    case SCANNER: return "Scanner";
    case CHECKER: return "Checkerboard";
    default: return "";
  }
}
inline const char *stageName(Stage s) {
  switch(s) {
    case WEATHER: return "weather";
    case CLOCK_B: return "clock_before_pattern";
    case PATTERN: return "pattern";
    default: return "clock_before_weather";
  }
}
inline int triangle(int n, int half) {
  n %= half * 2; return n <= half ? n : half * 2 - n;
}
// Original sparse monochrome patterns on the 42 x 9 matrix, one frame every 100ms.
// Even checkerboard has gutters; peak lit pixels are below 120 for all patterns.
inline bool pixel(Pattern p, int x, int y, uint32_t frame) {
  switch (p) {
    case WAVE: {
      static const uint8_t heights[16] = {4,5,6,7,7,7,6,5,4,3,2,1,1,1,2,3};
      return y == heights[(x + frame / 2) % 16];
    }
    case STARS: {
      for (int i = 0; i < 10; ++i) {
        int sx = 2 + (i * 13) % 38, sy = 1 + (i * 5) % 7;
        int phase = (frame / 4 + i * 3) % 9;
        int dx = x - sx, dy = y - sy;
        if (phase < 7 && dx == 0 && dy == 0) return true;
        if (phase >= 3 && phase <= 5 &&
            ((dx == 0 && (dy == 1 || dy == -1)) ||
             (dy == 0 && (dx == 1 || dx == -1)))) return true;
      }
      return false;
    }
    case RAIN: {
      if (x % 4 != 1) return false;
      int head = (frame / 2 + (x * 7) % 13) % 13;
      return y == head || y == head - 1 || y == head - 2;
    }
    case SCANNER: {
      int pos = triangle(frame / 2, 41);
      return x == pos || ((x == pos - 1 || x == pos + 1) && y >= 2 && y <= 6);
    }
    case CHECKER: {
      // Scrolling checker tiles, 2x2 lights within 3x3 cells with dark gutters.
      int u = x + (frame / 4) % 6;
      return u % 3 < 2 && y % 3 < 2 && ((u / 3 + y / 3) % 2 == 0);
    }
    default: return false;
  }
}
// Five weather and five abstract phases in each randomized bag of ten
// eligible (fresh weather) selections. Unavailable weather does not consume a slot.
struct WeatherMixBag {
  bool bag[10] = {};
  uint8_t pos = 10;
  template <typename Rng> bool next(Rng rng) {
    if (pos==10) {
      for (uint8_t i=0;i<10;++i) bag[i]=i<5;
      for (int i=9;i>0;--i) {
        uint8_t j=rng()%(i+1);
        bool tmp=bag[i]; bag[i]=bag[j]; bag[j]=tmp;
      }
      pos=0;
    }
    return bag[pos++];
  }
};
enum WeatherScene : uint8_t {
  WX_SUN, WX_PARTLY, WX_CLOUD, WX_RAIN, WX_HEAVY, WX_THUNDER, WX_MOON, WX_FOG, WX_WIND, WX_COUNT
};
// Same HKO mapping as the static icon renderer. Unrecognized codes are not
// used for weather-responsive animation; they fall back to abstract patterns.
inline bool weatherSceneForHko(int code,WeatherScene &out) {
  if(code==50) out=WX_SUN;
  else if(code==51 || code==52) out=WX_PARTLY;
  else if(code==53 || code==54 || code==62 || code==63) out=WX_RAIN;
  else if(code==60 || code==61 || code==76) out=WX_CLOUD;
  else if(code==64) out=WX_HEAVY;
  else if(code==65) out=WX_THUNDER;
  else if((code>=70 && code<=75) || code==77) out=WX_MOON;
  else if(code>=83 && code<=85) out=WX_FOG;
  else if(code==80) out=WX_WIND;
  else return false;
  return true;
}
inline const char *weatherSceneName(WeatherScene s) {
  switch(s) {
    case WX_SUN: return "Sun";
    case WX_PARTLY: return "Partly cloudy";
    case WX_CLOUD: return "Clouds";
    case WX_RAIN: return "Light rain";
    case WX_HEAVY: return "Heavy rain";
    case WX_THUNDER: return "Thunder";
    case WX_MOON: return "Moon and stars";
    case WX_FOG: return "Fog";
    case WX_WIND: return "Wind";
    default: return "";
  }
}
using WeatherIconRows = uint16_t[WX_COUNT][9];
inline bool iconPixel(const WeatherIconRows &rows,WeatherScene icon,int x,int y,int ox,int oy=0) {
  const int u=x-ox,v=y-oy;
  return u>=0 && u<11 && v>=0 && v<9 && (rows[icon][v]&(1U<<u));
}
inline bool cloudCover(const WeatherIconRows &rows,int x,int y,int ox,int oy) {
  int u=x-ox,v=y-oy;
  if(u<0 || u>=11 || v<0 || v>=9) return false;
  uint16_t r=rows[WX_CLOUD][v];
  return (r & ((1U<<(u+1))-1)) && (r & (~((1U<<u)-1)));
}
// User-selected crescent, left-to-right bitmap bits. This animation mask is
// intentionally separate from the static weather icon.
static constexpr uint16_t MOON_ANIMATION_ROWS[9]={
  112, // 00001110000
  60, // 00111100000
  60, // 00111100000
  30, // 01111000000
  30, // 01111000000
  30, // 01111000000
  60, // 00111100000
  508, // 00111111100
  240, // 00001111000
};
inline bool moonAnimationPixel(int x,int y,uint32_t frame) {
  // Exact editor coordinates: 11x9 moon anchored at x=5, y=0.
  const int u=x-5;
  if(u>=0 && u<11 && y>=0 && y<9 && (MOON_ANIMATION_ROWS[y]&(1U<<u)))
    return true;
  static constexpr uint8_t starX[4]={19,25,32,38};
  static constexpr uint8_t starY[4]={2,6,3,6};
  for(int i=0;i<4;++i) {
    int dx=x-starX[i],dy=y-starY[i];
    if(dx==0 && dy==0) return true;
    // Fixed stars gently twinkle into crosses, matching the reviewed preview.
    // At the 5 Hz night frame rate the same effect naturally moves half as fast.
    if((frame/8+i*2)%7==2 &&
       ((dx==0 && (dy==1 || dy==-1)) || (dy==0 && (dx==1 || dx==-1))))
      return true;
  }
  return false;
}
// Reuse the existing 11x9 icon masks. All motion is procedural at the existing
// 10 Hz cadence; no frame banks, downloads, floating point or dynamic allocation.
inline bool weatherPixel(WeatherScene scene,int x,int y,uint32_t frame,const WeatherIconRows &rows) {
  switch(scene) {
    case WX_SUN: {
      int ox=15+triangle((frame/10)%6,3);
      int u=x-ox;
      bool centre=u>=3 && u<=7 && y>=2 && y<=6;
      bool rays=(frame/6)%4!=0;
      return (centre || rays) && iconPixel(rows,WX_SUN,x,y,ox);
    }
    case WX_PARTLY: {
      int cx=10+triangle((frame/4)%30,15);
      return iconPixel(rows,WX_CLOUD,x,y,cx,1) ||
          (!cloudCover(rows,x,y,cx,1) && iconPixel(rows,WX_SUN,x,y,7));
    }
    case WX_CLOUD: {
      int a=int((frame/4)%53)-11;
      int b=int((frame/4+26)%53)-11;
      return iconPixel(rows,WX_CLOUD,x,y,a) || iconPixel(rows,WX_CLOUD,x,y,b,1);
    }
    case WX_RAIN:
    case WX_HEAVY:
    case WX_THUNDER: {
      bool thunder=scene==WX_THUNDER,heavy=scene!=WX_RAIN;
      bool cloud=y<5 && (iconPixel(rows,WX_RAIN,x,y,5) ||
                         (!thunder && iconPixel(rows,WX_RAIN,x,y,26)));
      bool rain=false;
      if(y>=6 && (!thunder || x<23)) {
        int spacing=heavy?3:5;
        if(x%spacing==1) {
          int head=int((frame/(heavy?1:2)+x*3)%5);
          int row=y-6;
          rain=row==head || (heavy && row==head-1);
        }
      }
      // One slow, isolated bolt per twelve seconds, never a full-screen flash.
      bool bolt=thunder && frame%120>=25 && frame%120<35 &&
                          iconPixel(rows,WX_THUNDER,x,y,26);
      return cloud || rain || bolt;
    }
    case WX_MOON:
      return moonAnimationPixel(x,y,frame);
    case WX_FOG: {
      if(y!=2 && y!=4 && y!=6) return false;
      return ((x+frame/4+(y-2)*3)%20)<12;
    }
    case WX_WIND: {
      int a=int((frame/3)%53)-11;
      int b=int((frame/3+26)%53)-11;
      return iconPixel(rows,WX_WIND,x,y,a) || iconPixel(rows,WX_WIND,x,y,b);
    }
    default: return false;
  }
}
// Separate night rotation: no weather or bus information, and no effect
// on the daytime carousel or its 50/50 shuffle bag.
constexpr uint32_t NIGHT_CLOCK_MS = 240000UL;
constexpr uint32_t NIGHT_PATTERN_MS = 24000UL;
constexpr uint32_t DAY_FRAME_MS = 100UL;
constexpr uint32_t NIGHT_FRAME_MS = 200UL;
struct NightCycle {
  bool active=false, pattern=false;
  uint32_t started=0;
  void reset() { active=false; pattern=false; }
  bool update(bool eligible,uint32_t now) {
    if (!eligible) { reset(); return false; }
    if (!active) { active=true; pattern=false; started=now; return true; }
    if (uint32_t(now-started) < (pattern?NIGHT_PATTERN_MS:NIGHT_CLOCK_MS)) return false;
    pattern=!pattern; started=now; return true;
  }
};
enum NightPattern : uint8_t { NIGHT_WAVE, NIGHT_STARS, NIGHT_MOON, NIGHT_CLOUDS, NIGHT_COUNT };
struct NightBag {
  uint8_t bag[NIGHT_COUNT]={};
  uint8_t pos=NIGHT_COUNT, previous=NIGHT_COUNT;
  template <typename Rng> NightPattern next(Rng rng) {
    if(pos==NIGHT_COUNT) {
      for(uint8_t i=0;i<NIGHT_COUNT;++i) bag[i]=i;
      for(int i=NIGHT_COUNT-1;i>0;--i) {
        uint8_t j=rng()%(i+1), tmp=bag[i]; bag[i]=bag[j]; bag[j]=tmp;
      }
      if(bag[0]==previous) {
        uint8_t tmp=bag[0]; bag[0]=bag[1]; bag[1]=tmp;
      }
      pos=0;
    }
    previous=bag[pos++];
    return NightPattern(previous);
  }
};
inline const char *nightPatternName(NightPattern p) {
  switch(p) {
    case NIGHT_WAVE: return "Wave";
    case NIGHT_STARS: return "Stars";
    case NIGHT_MOON: return "Moon and stars";
    case NIGHT_CLOUDS: return "Drifting clouds";
    default: return "";
  }
}
// Calm selections reuse the existing sparse graphics at half their daytime
// motion speed. They are independent of the live weather (no lightning,
// scanner, heavy rain or checkerboard).
inline bool nightPixel(NightPattern p,int x,int y,uint32_t frame,const WeatherIconRows &rows) {
  switch(p) {
    case NIGHT_WAVE: return pixel(WAVE,x,y,frame);
    case NIGHT_STARS: return pixel(STARS,x,y,frame);
    case NIGHT_MOON: return weatherPixel(WX_MOON,x,y,frame,rows);
    case NIGHT_CLOUDS: return weatherPixel(WX_CLOUD,x,y,frame,rows);
    default: return false;
  }
}
inline int hour12(int hour) { return hour % 12 ? hour % 12 : 12; }
} // namespace ambient
