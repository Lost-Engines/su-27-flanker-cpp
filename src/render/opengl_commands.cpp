#include "opengl_commands.h"
#include "io/binary.h"
#include <algorithm>
#include <bit>

namespace flanker {
std::optional<opengl_polygon> prepare_opengl_polygon(draw_command const &c,int width,int height,point2s origin) {
  if(c.points.size()<3) { return {}; }
  auto const outside{[&](size_t axis,int bound,bool less) {
    return std::ranges::all_of(c.points,[&](point2s p) { return less ? p[axis]<bound : p[axis]>bound; });
  }};
  if(outside(0,-width/2,true) || outside(0,width/2,false) || outside(1,-height/2,true) || outside(1,height/2,false)) { return {}; }
  opengl_polygon result; for(auto p : c.points) { result.points.push_back({p[0],p[1]}); } result.smooth = !c.shades.empty();
  if(result.smooth) {
    if(c.shades.size()!=c.points.size()) { throw format_error{"vertex shade count differs from geometry"}; }
    result.colours = c.shades;
  } else {
    auto const &p{result.points};
    if((p[0][0]==p[1][0] && p[1][0]==p.back()[0]) || (p[0][0]!=p[1][0] && p[0][1]==p[1][1] && p[1][1]==p.back()[1])) { result.points.erase(result.points.begin()); }
    result.colours.assign(result.points.size(),c.colour);
    result.stipple = c.mode==6; result.blend = c.mode!=0 && !result.stipple;
    if(result.stipple) { for(size_t i{0}; i<result.mask.size(); ++i) { result.mask[i] = c.pattern[(i/4)%8]; } }
    if(result.blend) { result.alpha = static_cast<uint8_t>(std::popcount(static_cast<uint16_t>(c.pattern[0] | uint16_t{c.pattern[1]}<<8))*17); }
  }
  // The original translation guard only checks X; keep that observable quirk.
  if(origin[0]!=width/2) { for(auto &p : result.points) { p[0] += origin[0]-width/2; p[1] += origin[1]-height/2; } }
  return result;
}
} // namespace flanker
