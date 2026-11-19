#include "room_scene.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <utility>

#include "image.h"
#include "random.h"

namespace engine {

namespace {

using gen::map::Kind;
using gen::map::kTile;

// Ingombro dei piedi: abbastanza piccolo da passare in un corridoio largo un tile.
constexpr int kFeetHalfW = 10;
constexpr int kFeetH = 10;
constexpr int kNpcHalfW = 14;
constexpr int kNpcH = 12;
// Quanto arriva la mano oltre i piedi: copre il vecchio punto davanti a Tommi in ogni direzione.
constexpr int kReach = 18;
constexpr uint16_t kIdleForever = 0xFFFF;  // nessun posto suo nella stanza: resta dov'è
constexpr int kMaxSpots = 8;

constexpr int kDx[] = {1, -1, 0, 0};
constexpr int kDy[] = {0, 0, 1, -1};

bool inside(const gen::map::Object& o, int x, int y) {
  return x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h;
}

bool overlaps(int ax0, int ay0, int ax1, int ay1, int bx0, int by0, int bx1, int by1) {
  return ax0 < bx1 && bx0 < ax1 && ay0 < by1 && by0 < ay1;
}

// I piedi di Tommi in (px, py) toccano quelli dell'NPC?
bool feet_touch(int px, int py, const Actor& npc) {
  return overlaps(px - kFeetHalfW, py - kFeetH, px + kFeetHalfW, py, npc.x() - kNpcHalfW, npc.y() - kNpcH,
                  npc.x() + kNpcHalfW, npc.y());
}

// Fermo da tre a nove secondi prima di andare in un altro dei suoi posti.
uint16_t idle_ticks(uint32_t random) { return static_cast<uint16_t>(90 + (random >> 8) % 180); }

Facing opposite(Facing f) { return static_cast<Facing>((static_cast<int>(f) + 2) % 4); }

int toward(int from, int to, int speed) {
  if (to > from) return from + (to - from < speed ? to - from : speed);
  return from - (from - to < speed ? from - to : speed);
}

// Un passo verso (x, y); con x_first si finisce l'orizzontale prima di scendere o salire.
void step(Actor& a, int x, int y, int speed, bool x_first) {
  int nx = a.x(), ny = a.y();
  if (nx != x) nx = toward(nx, x, speed);
  if (ny != y && (!x_first || nx == x)) ny = toward(ny, y, speed);
  if (nx != a.x()) a.face(nx < a.x() ? Facing::Left : Facing::Right);
  else if (ny != a.y()) a.face(ny < a.y() ? Facing::Up : Facing::Down);
  a.place(nx, ny);
}

}  // namespace

RoomScene::RoomScene(SceneManager& scenes, const gen::img::Image& player) : scenes_(scenes) {
  player_.setup(&player);
}

bool RoomScene::start_in(const char* room, const char* spawn) { return load(room, spawn); }

bool RoomScene::go_to(const char* room, const char* spawn) {
  if (scenes_.transitioning() || !gen::map::find(room)) return false;
  pending_room_ = room;
  pending_spawn_ = spawn;
  scenes_.change(this);
  return true;
}

void RoomScene::enter() {
  if (!pending_room_) return;
  load(pending_room_, pending_spawn_);
  pending_room_ = nullptr;
  pending_spawn_ = nullptr;
}

bool RoomScene::load(const char* room_name, const char* spawn_name) {
  const gen::map::Room* room = gen::map::find(room_name);
  if (!room) {
    char message[64];
    std::snprintf(message, sizeof(message), "stanza inesistente: %s", room_name);
    platform::log(message);
    return false;
  }
  room_ = room;

  const gen::map::Object* spawn = find_spawn(spawn_name);
  if (!spawn) {
    char message[64];
    std::snprintf(message, sizeof(message), "spawn inesistente in %s: %s", room_name, spawn_name);
    platform::log(message);
  }
  const int x = spawn ? spawn->x : gen::map::kWidth * kTile / 2;
  const int y = spawn ? spawn->y : gen::map::kHeight * kTile / 2;
  player_.place(x, y);
  player_.set_walking(false);
  player_.visible = true;  // come per gli NPC, un "hide actor tommi" vale solo nella sua stanza

  player_walk_ = Walker();
  arrival_ = {static_cast<int16_t>(x), static_cast<int16_t>(y)};
  late_ticks_ = 0;
  const char* companion = follower(room_->name);
  npc_count_ = 0;
  follower_ = -1;
  for (int i = 0; i < room_->object_count && npc_count_ < kMaxNpcs; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind != Kind::Npc) continue;
    const bool is_companion = companion && std::strcmp(o.actor, companion) == 0;
    // Chi segue Tommi è uno solo, anche se la mappa lo mette in due posti alternativi.
    if (is_companion && follower_ >= 0) continue;
    Npc* npc = add_npc(o.actor, &o);
    if (!npc) continue;
    npc->actor.place(o.x, o.y);
    Facing facing = Facing::Down;
    parse_facing(o.facing, facing);
    npc->actor.face(facing);
    if (is_companion) follower_ = static_cast<int>(npc - npcs_);
  }
  if (companion && follower_ < 0) {
    if (Npc* npc = add_npc(companion, nullptr)) follower_ = static_cast<int>(npc - npcs_);
  }
  if (follower_ >= 0) {
    npcs_[follower_].actor.face(player_.facing());
    start_following(follower_);
    place_behind_player(npcs_[follower_].actor);
    reset_trail();
  }
  // Valgono per questa visita: le scene "una volta per sempre" le decidono i flag seen_* salvati.
  triggers_inside_ = 0;
  triggers_fired_ = 0;
  on_room_entered(room_->name, spawn_name);
  return true;
}

RoomScene::Npc* RoomScene::add_npc(const char* actor, const gen::map::Object* object) {
  if (npc_count_ > kMaxNpcs) return nullptr;
  char sheet_name[40];
  std::snprintf(sheet_name, sizeof(sheet_name), "sprites/%s", actor);
  const gen::img::Image* sheet = gen::img::find(sheet_name);
  if (!sheet) return nullptr;
  Npc& npc = npcs_[npc_count_++];
  npc.object = object;
  npc.name = actor;
  npc.companion = false;
  npc.follows = false;
  npc.walk = Walker();
  npc.idle_ticks = idle_ticks(lcg_next(random_));
  npc.actor.setup(sheet);
  npc.actor.set_walking(false);
  npc.actor.visible = true;  // un "hide actor" vale solo nella stanza in cui è stato dato
  return &npc;
}

void RoomScene::start_following(int index) {
  Npc& npc = npcs_[index];
  npc.companion = true;
  npc.follows = true;
  npc.walk = Walker();
  follower_ = index;
}

void RoomScene::place_behind_player(Actor& actor) {
  const int d = kTrail * kSpeed;
  const int x = player_.x(), y = player_.y();
  int fx = 0, fy = 0;  // verso in cui guarda Tommi
  switch (player_.facing()) {
    case Facing::Down: fy = 1; break;
    case Facing::Up: fy = -1; break;
    case Facing::Left: fx = -1; break;
    case Facing::Right: fx = 1; break;
  }
  // Dietro c'è spesso il muro della porta appena attraversata: allora di fianco,
  // e davanti solo se non resta altro, perché poi dovrebbe tornare indietro attraverso Tommi.
  const int offsets[][2] = {{-fx, -fy}, {fy, fx}, {-fy, -fx}, {fx, fy}};
  for (const auto& o : offsets) {
    const int nx = x + o[0] * d, ny = y + o[1] * d;
    if (!walk_clear(actor, nx, ny, x, y)) continue;
    actor.place(nx, ny);
    return;
  }
  actor.place(x, y);
}

// Riempie la scia con una linea dritta da lei a Tommi: da lì in poi ricalca i suoi passi.
void RoomScene::reset_trail() {
  const Actor& a = npcs_[follower_].actor;
  const int fx = a.x(), fy = a.y(), dx = player_.x() - fx, dy = player_.y() - fy;
  for (int i = 0; i < kTrail; ++i) {
    trail_[i] = {static_cast<int16_t>(fx + dx * (i + 1) / kTrail), static_cast<int16_t>(fy + dy * (i + 1) / kTrail)};
  }
  trail_count_ = kTrail;
  follow_target_ = {static_cast<int16_t>(fx), static_cast<int16_t>(fy)};
  follow_at_ = follow_target_;
  player_at_ = {static_cast<int16_t>(player_.x()), static_cast<int16_t>(player_.y())};
}

void RoomScene::follower_arrives_later(int ticks) {
  if (follower_ < 0 || ticks <= 0) return;
  Actor& a = npcs_[follower_].actor;
  // Entra dall'uscita più vicina al punto in cui è entrato Tommi, appena dentro la soglia.
  int x = arrival_.x, y = arrival_.y, best = std::numeric_limits<int>::max();
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind != Kind::Exit) continue;
    const int cx = arrival_.x < o.x ? o.x : arrival_.x >= o.x + o.w ? o.x + o.w - 1 : arrival_.x;
    const int cy = arrival_.y < o.y ? o.y : arrival_.y > o.y + o.h ? o.y + o.h : arrival_.y;
    const int d = std::abs(cx - arrival_.x) + std::abs(cy - arrival_.y);
    if (d >= best) continue;
    best = d;
    x = cx;
    y = cy;
  }
  // Le soglie dei passaggi stanno contro il muro, e lei ha i piedi più larghi di Tommi:
  // si scosta verso il punto d'arrivo quanto basta.
  while ((x != arrival_.x || y != arrival_.y) && !walk_clear(a, x, y, x, y)) {
    x = toward(x, arrival_.x, 1);
    y = toward(y, arrival_.y, 1);
  }
  a.place(x, y);
  a.face(player_.facing());
  a.visible = false;
  late_ticks_ = ticks;
}

void RoomScene::refresh_follower() {
  if (!room_) return;
  const char* companion = follower(room_->name);
  if (follower_ >= 0 && (!companion || std::strcmp(npcs_[follower_].name, companion) != 0)) {
    npcs_[follower_].follows = false;
    if (npcs_[follower_].walk.mode == Walk::Chase) npcs_[follower_].walk = Walker();
    if (late_ticks_ > 0) npcs_[follower_].actor.visible = true;
    late_ticks_ = 0;
    follower_ = -1;
  }
  if (!companion || follower_ >= 0) return;
  int index = -1;
  for (int i = 0; i < npc_count_; ++i) {
    if (std::strcmp(npcs_[i].name, companion) != 0) continue;
    if (index < 0 || shown(npcs_[i])) index = i;
    if (shown(npcs_[i])) break;
  }
  if (index < 0) {
    Npc* npc = add_npc(companion, nullptr);
    if (!npc) return;
    index = static_cast<int>(npc - npcs_);
    npc->actor.face(player_.facing());
    start_following(index);
    place_behind_player(npc->actor);
  } else {
    // Era nascosta da visible_if: da adesso conta solo hide/show actor.
    if (!shown(npcs_[index])) npcs_[index].actor.visible = true;
    start_following(index);
  }
  reset_trail();
}

const gen::map::Object* RoomScene::find_spawn(const char* name) const {
  if (!room_ || !name) return nullptr;
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind == Kind::Spawn && std::strcmp(o.name, name) == 0) return &o;
  }
  return nullptr;
}

bool RoomScene::walk(const char* name, int x, int y) {
  const Actor* actor = find_actor(name);
  if (!actor) return false;
  Walker* walker = nullptr;
  if (actor == &player_) {
    walker = &player_walk_;
  } else {
    for (int i = 0; i < npc_count_; ++i) {
      if (&npcs_[i].actor == actor) {
        walker = &npcs_[i].walk;
        break;
      }
    }
  }
  if (!walker) return false;
  *walker = {Walk::Script, static_cast<int16_t>(x), static_cast<int16_t>(y), 0, 0};
  next_leg(*walker, *actor);
  return walker->mode != Walk::None;
}

bool RoomScene::map_free(int x0, int y0, int x1, int y1) const {
  if (!room_ || x0 < 0 || y0 < 0 || x1 > gen::map::kWidth * kTile || y1 > gen::map::kHeight * kTile) return false;
  for (int cy = y0 / kTile; cy <= (y1 - 1) / kTile; ++cy) {
    for (int cx = x0 / kTile; cx <= (x1 - 1) / kTile; ++cx) {
      if (room_->solid[cy * gen::map::kWidth + cx]) return false;
    }
  }
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind == Kind::Wall && overlaps(x0, y0, x1, y1, o.x, o.y, o.x + o.w, o.y + o.h) && visible(o)) return false;
  }
  return true;
}

bool RoomScene::walk_clear(const Actor& actor, int x, int y, int tx, int ty) const {
  const int half_w = &actor == &player_ ? kFeetHalfW : kNpcHalfW;
  const int height = &actor == &player_ ? kFeetH : kNpcH;
  const int left = x < tx ? x : tx, right = x > tx ? x : tx;
  const int top = y < ty ? y : ty, bottom = y > ty ? y : ty;
  // step(..., true) completa prima l'orizzontale, poi la verticale.
  return map_free(left - half_w, y - height, right + half_w, y) &&
         map_free(tx - half_w, top - height, tx + half_w, bottom) &&
         others_clear(actor, left - half_w, y - height, right + half_w, y) &&
         others_clear(actor, tx - half_w, top - height, tx + half_w, bottom);
}

// Chi cammina gira intorno agli altri personaggi. Chi è già addosso a lui non conta,
// altrimenti nessuno dei due riuscirebbe più a staccarsi.
bool RoomScene::others_clear(const Actor& actor, int x0, int y0, int x1, int y1) const {
  if (&actor == &player_) return true;
  for (int i = 0; i < npc_count_; ++i) {
    const Actor& other = npcs_[i].actor;
    if (&other == &actor || !shown(npcs_[i]) || !other.visible) continue;
    const int ox0 = other.x() - kNpcHalfW, oy0 = other.y() - kNpcH, ox1 = other.x() + kNpcHalfW, oy1 = other.y();
    if (overlaps(actor.x() - kNpcHalfW, actor.y() - kNpcH, actor.x() + kNpcHalfW, actor.y(), ox0, oy0, ox1, oy1)) continue;
    if (overlaps(x0, y0, x1, y1, ox0, oy0, ox1, oy1)) return false;
  }
  return true;
}

// Mezzi tile: i corridoi da 24 px fra i banchi non contengono un tile intero da 32.
// Ogni arco controlla tutto l'ingombro dei piedi, anche tra i due punti della griglia.
void RoomScene::next_leg(Walker& walker, const Actor& actor) const {
  constexpr int kGrid = kTile / 2;
  constexpr int kW = gen::map::kWidth * 2, kH = gen::map::kHeight * 2;
  constexpr uint16_t kUnreached = 0xFFFF;
  walker.leg_x = walker.x;
  walker.leg_y = walker.y;
  if (walk_clear(actor, actor.x(), actor.y(), walker.x, walker.y)) return;
  uint16_t dist[kW * kH];
  std::memset(dist, 0xFF, sizeof(dist));  // tutto kUnreached
  uint16_t queue[kW * kH];
  int head = 0, tail = 0;
  const int tx = walker.x / kGrid, ty = walker.y / kGrid;
  for (int cy = ty - 1; cy <= ty + 1; ++cy) {
    for (int cx = tx - 1; cx <= tx + 1; ++cx) {
      if (cx < 0 || cy < 0 || cx >= kW || cy >= kH ||
          !walk_clear(actor, cx * kGrid, cy * kGrid, walker.x, walker.y)) continue;
      dist[cy * kW + cx] = 0;
      queue[tail++] = static_cast<uint16_t>(cy * kW + cx);
    }
  }
  while (head < tail) {
    const int at = queue[head++], ax = at % kW, ay = at / kW;
    for (int d = 0; d < 4; ++d) {
      const int nx = ax + kDx[d], ny = ay + kDy[d];
      if (nx < 0 || ny < 0 || nx >= kW || ny >= kH || dist[ny * kW + nx] != kUnreached ||
          !walk_clear(actor, nx * kGrid, ny * kGrid, ax * kGrid, ay * kGrid)) continue;
      dist[ny * kW + nx] = static_cast<uint16_t>(dist[at] + 1);
      queue[tail++] = static_cast<uint16_t>(ny * kW + nx);
    }
  }
  const int cx = actor.x() / kGrid, cy = actor.y() / kGrid;
  constexpr int kNoLeg = std::numeric_limits<int>::max();
  int best = kNoLeg;
  for (int ny = cy - 1; ny <= cy + 1; ++ny) {
    for (int nx = cx - 1; nx <= cx + 1; ++nx) {
      if (nx < 0 || ny < 0 || nx >= kW || ny >= kH || dist[ny * kW + nx] == kUnreached) continue;
      const int x = nx * kGrid, y = ny * kGrid;
      if ((x == actor.x() && y == actor.y()) || !walk_clear(actor, actor.x(), actor.y(), x, y)) continue;
      const int dx = x > actor.x() ? x - actor.x() : actor.x() - x;
      const int dy = y > actor.y() ? y - actor.y() : actor.y() - y;
      const int score = dist[ny * kW + nx] * kGrid + dx + dy;
      if (score >= best) continue;
      best = score;
      walker.leg_x = static_cast<int16_t>(x);
      walker.leg_y = static_cast<int16_t>(y);
    }
  }
  if (best == kNoLeg) {
    walker.mode = Walk::None;
    walker.leg_x = static_cast<int16_t>(actor.x());
    walker.leg_y = static_cast<int16_t>(actor.y());
    platform::log("camminata senza percorso libero");
  }
}

bool RoomScene::walking() const {
  if (player_walk_.mode == Walk::Script) return true;
  for (int i = 0; i < npc_count_; ++i) {
    if (npcs_[i].walk.mode == Walk::Script) return true;
  }
  return false;
}

void RoomScene::say(const DialogBox::Line& line) {
  dialog_.set_on_top(player_.y() > 200);
  dialog_.open(line);
}

void RoomScene::ask(const char* const* options, int count, bool force_bottom, DialogBox::Frame frame,
                    const DialogBox::FrameStyle* style) {
  choice_.open(options, count, !force_bottom && player_.y() > 200, frame, style);
}

Actor* RoomScene::find_actor(const char* name) {
  if (!name) return nullptr;
  if (std::strcmp(name, "tommi") == 0) return &player_;
  Actor* hidden = nullptr;
  for (int i = 0; i < npc_count_; ++i) {
    Npc& npc = npcs_[i];
    if (std::strcmp(npc.name, name) != 0) continue;
    if (shown(npc) && npc.actor.visible) return &npc.actor;
    if (!hidden) hidden = &npc.actor;
  }
  // Gli script devono poter ritrovare anche chi hanno nascosto, per mostrarlo di nuovo.
  return hidden;
}

bool RoomScene::shown(const Npc& npc) const {
  return npc.companion || !npc.object ? npc.actor.visible : visible(*npc.object);
}

bool RoomScene::visible(const gen::map::Object& o) const {
  if (!o.condition) return true;
  return o.condition[0] == '!' ? !condition(o.condition + 1) : condition(o.condition);
}

bool RoomScene::blocked(int x, int y) const {
  if (!map_free(x - kFeetHalfW, y - kFeetH, x + kFeetHalfW, y)) return true;
  for (int i = 0; i < npc_count_; ++i) {
    if (npcs_[i].follows || !shown(npcs_[i])) continue;
    const Actor& a = npcs_[i].actor;
    // Se qualcuno gli è finito addosso camminando, Tommi deve potersene staccare.
    if (feet_touch(player_.x(), player_.y(), a)) continue;
    if (feet_touch(x, y, a)) return true;
  }
  return false;
}

void RoomScene::move_player(const Input& input) {
  int dx = 0;
  int dy = 0;
  if (input.held(platform::BTN_LEFT)) dx -= kSpeed;
  if (input.held(platform::BTN_RIGHT)) dx += kSpeed;
  if (input.held(platform::BTN_UP)) dy -= kSpeed;
  if (input.held(platform::BTN_DOWN)) dy += kSpeed;
  int tx = 0, ty = 0;
  if (dx == 0 && dy == 0 && input.dragging(tx, ty)) {
    const int across = tx - player_.x(), down = ty - player_.y();
    if (std::abs(across) > 6) dx = across < 0 ? -kSpeed : kSpeed;
    if (std::abs(down) > 6) dy = down < 0 ? -kSpeed : kSpeed;
  }

  if (dy != 0) player_.face(dy < 0 ? Facing::Up : Facing::Down);
  if (dx != 0) player_.face(dx < 0 ? Facing::Left : Facing::Right);

  // Un asse alla volta: contro un muro si scivola lungo il bordo invece di fermarsi.
  int x = player_.x();
  int y = player_.y();
  if (dx != 0 && !blocked(x + dx, y)) x += dx;
  if (dy != 0 && !blocked(x, y + dy)) y += dy;
  // Contro uno spigolo, con un varco a pochi pixel di lato, si scivola verso il varco:
  // i passaggi stretti (tra cattedra e banchi, per esempio) non chiedono la mira al pixel.
  if ((dx == 0) != (dy == 0) && x == player_.x() && y == player_.y()) {
    const int side = nudge_toward_gap(x, y, dx, dy);
    if (dx != 0) y += side;
    else x += side;
  }
  player_.place(x, y);
  player_.set_walking(dx != 0 || dy != 0);
}

int RoomScene::nudge_toward_gap(int x, int y, int dx, int dy) const {
  // Al massimo metà dei piedi di lato: oltre, vuol dire che si sta andando addosso all'oggetto, non al suo spigolo.
  const int reach = std::min(2 * kSpeed, (dx ? kFeetH : 2 * kFeetHalfW) / 2);
  for (int off = kSpeed; off <= reach; off += kSpeed) {
    bool open[2] = {};
    for (int s = 0; s < 2; ++s) {
      const int o = s ? off : -off;
      const int sx = dx ? 0 : o, sy = dx ? o : 0;
      // Il varco conta solo se ci si arriva di lato senza attraversare niente.
      bool clear = true;
      for (int k = kSpeed; k <= off && clear; k += kSpeed) {
        clear = !blocked(x + (sx ? (o < 0 ? -k : k) : 0), y + (sy ? (o < 0 ? -k : k) : 0));
      }
      open[s] = clear && !blocked(x + sx + dx, y + sy + dy);
    }
    // Varchi alla stessa distanza da tutte e due le parti: Tommi è davanti al centro di qualcosa.
    if (open[0] != open[1]) return open[1] ? kSpeed : -kSpeed;
    if (open[0]) return 0;
  }
  return 0;
}

void RoomScene::interact() {
  const int x = player_.x(), y = player_.y();
  int px = x;
  int py = y - 6;
  // Striscia davanti ai piedi, larga quanto loro: arriva a ciò che tocchi da ogni lato,
  // non a ciò che sta oltre un mobile.
  int rx0 = x - kFeetHalfW, ry0 = y - kFeetH, rx1 = x + kFeetHalfW, ry1 = y;
  switch (player_.facing()) {
    case Facing::Down: py += 22; ry0 = y; ry1 = y + kReach; break;
    case Facing::Up: py -= 22; ry1 = ry0; ry0 -= kReach; break;
    case Facing::Left: px -= 24; rx1 = rx0; rx0 -= kReach; break;
    case Facing::Right: px += 24; rx0 = rx1; rx1 += kReach; break;
  }
  // Vince ciò che contiene il punto davanti a Tommi, poi ciò che occupa più striscia.
  const auto score = [&](int x0, int y0, int x1, int y1) {
    if (px >= x0 && px < x1 && py >= y0 && py < y1) return 1 << 20;
    const int w = (x1 < rx1 ? x1 : rx1) - (x0 > rx0 ? x0 : rx0);
    const int h = (y1 < ry1 ? y1 : ry1) - (y0 > ry0 ? y0 : ry0);
    return w > 0 && h > 0 ? w * h : 0;
  };
  int best = 0;
  Npc* best_npc = nullptr;
  const char* best_script = nullptr;
  for (int i = 0; i < npc_count_; ++i) {
    Npc& npc = npcs_[i];
    if (!shown(npc)) continue;
    const char* script = npc.object ? npc.object->script : follower_script();
    const Actor& a = npc.actor;
    // La testa può sporgere davanti a Tommi anche quando i piedi sono dietro di lui.
    const bool ahead = player_.facing() == Facing::Up      ? a.y() < y
                       : player_.facing() == Facing::Down ? a.y() > y
                       : player_.facing() == Facing::Left ? a.x() < x
                                                         : a.x() > x;
    if (!ahead) continue;
    const int s = script ? score(a.x() - 18, a.y() - 44, a.x() + 18, a.y() + 4) : 0;
    if (s > best) {
      best = s;
      best_npc = &npc;
      best_script = script;
    }
  }
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind != Kind::Interact || !visible(o)) continue;
    const int s = score(o.x, o.y, o.x + o.w, o.y + o.h);
    if (s > best) {
      best = s;
      best_npc = nullptr;
      best_script = o.script;
    }
  }
  if (!best_script) return;
  if (best_npc) best_npc->actor.face(opposite(player_.facing()));
  on_script(best_script);
}

void RoomScene::check_exits_and_triggers() {
  const int x = player_.x();
  const int y = player_.y() - 1;
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    const bool in = inside(o, x, y) && visible(o);
    if (o.kind == Kind::Exit && in) {
      go_to(o.to_room, o.to_spawn);
      return;
    }
    if (o.kind != Kind::Trigger) continue;
    // Scatta entrando, non a ogni tick passato dentro.
    const uint64_t bit = uint64_t{1} << (i % 64);
    const bool was_in = triggers_inside_ & bit;
    triggers_inside_ = in ? (triggers_inside_ | bit) : (triggers_inside_ & ~bit);
    if (in && !was_in && !(o.once && (triggers_fired_ & bit))) {
      triggers_fired_ |= bit;
      on_script(o.script);
      return;
    }
  }
}

void RoomScene::update_follower() {
  if (follower_ < 0) return;
  Npc& f = npcs_[follower_];
  if (!f.follows) return;
  if (late_ticks_ > 0) {
    if (--late_ticks_ > 0) return;
    // Se lui è ancora fermo sulla soglia lei aspetta dietro la porta, invece di comparirgli addosso.
    if (feet_touch(player_.x(), player_.y(), f.actor)) {
      late_ticks_ = 1;
      return;
    }
    f.actor.visible = true;
    if (f.walk.mode == Walk::None) {
      f.walk = {Walk::Chase, static_cast<int16_t>(player_.x()), static_cast<int16_t>(player_.y()), 0, 0};
      next_leg(f.walk, f.actor);
    }
  }
  if (f.walk.mode == Walk::Chase) {
    chase(f);
    return;
  }
  if (f.walk.mode != Walk::None) return;
  if (f.actor.x() != follow_at_.x || f.actor.y() != follow_at_.y) reset_trail();

  const int dx = player_.x() - player_at_.x, dy = player_.y() - player_at_.y;
  if (dx > 2 * kSpeed || dx < -2 * kSpeed || dy > 2 * kSpeed || dy < -2 * kSpeed) {
    reset_trail();  // Tommi spostato da uno script: niente scorciatoie attraverso i muri
  } else if (dx != 0 || dy != 0) {
    player_at_ = {static_cast<int16_t>(player_.x()), static_cast<int16_t>(player_.y())};
    const bool aside = make_way(f.actor, dx, dy);
    record_step(!aside);
  }
  step(f.actor, follow_target_.x, follow_target_.y, 2 * kSpeed, false);
  follow_at_ = {static_cast<int16_t>(f.actor.x()), static_cast<int16_t>(f.actor.y())};
}

// Un passo di Tommi nella scia. Se torna sui suoi passi il giro fatto nel frattempo si cancella:
// altrimenti lei andrebbe avanti fin dove si era girato, passandogli attraverso.
void RoomScene::record_step(bool advance) {
  const Point p = player_at_;
  const auto near = [&p](Point q) { return std::abs(q.x - p.x) + std::abs(q.y - p.y) < 3 * kSpeed; };
  if (near(follow_target_)) {
    trail_count_ = 0;
    return;
  }
  for (int i = trail_count_ - 3; i >= 0; --i) {
    if (near(trail_[i])) {
      trail_count_ = i + 1;
      return;
    }
  }
  if (trail_count_ == kTrail) {
    if (advance) follow_target_ = trail_[0];
    for (int i = 1; i < kTrail; ++i) trail_[i - 1] = trail_[i];
    --trail_count_;
  }
  trail_[trail_count_++] = p;
}

// Se Tommi le cammina incontro, lei si scansa di lato invece di farsi attraversare.
bool RoomScene::make_way(const Actor& a, int dx, int dy) {
  const bool across = dx != 0;  // va in orizzontale: lei si sposta in verticale, e viceversa
  if (across && dy != 0) return false;
  const int ahead = across ? (a.x() - player_.x()) * (dx > 0 ? 1 : -1) : (a.y() - player_.y()) * (dy > 0 ? 1 : -1);
  const int side = across ? a.y() - player_.y() : a.x() - player_.x();
  const int along_gap = across ? kNpcHalfW + kFeetHalfW : kNpcH;
  const int side_gap = across ? kNpcH : kNpcHalfW + kFeetHalfW;
  // Parte appena in tempo per non toccarlo: girarsi verso di lei per parlarle non la sposta.
  const int ticks = (side_gap + 2 * kSpeed - 1) / (2 * kSpeed);
  const int lead = (ticks - 1) * kSpeed;
  if (ahead <= -along_gap || ahead >= along_gap + lead || side >= side_gap || side <= -side_gap) return false;
  // Dal lato dove sta già; a pari merito dietro di lui, in alto o a sinistra.
  const int first = side > 0 ? 1 : -1;
  for (int dir : {first, -first}) {
    const int x = across ? a.x() : player_.x() + dir * side_gap;
    const int y = across ? player_.y() + dir * side_gap : a.y();
    if (!walk_clear(a, a.x(), a.y(), x, y)) continue;
    follow_target_ = {static_cast<int16_t>(x), static_cast<int16_t>(y)};
    return true;
  }
  return false;
}

// Arrivata dopo di lui: lo insegue girando attorno ai mobili, poi torna sulla sua scia.
void RoomScene::chase(Npc& f) {
  Actor& a = f.actor;
  const int gap = std::abs(player_.x() - a.x()) + std::abs(player_.y() - a.y());
  if (gap <= kTrail * kSpeed && walk_clear(a, a.x(), a.y(), player_.x(), player_.y())) {
    f.walk = Walker();
    reset_trail();
    return;
  }
  step(a, f.walk.leg_x, f.walk.leg_y, 2 * kSpeed, true);
  if (a.x() == f.walk.leg_x && a.y() == f.walk.leg_y) {
    f.walk.x = static_cast<int16_t>(player_.x());
    f.walk.y = static_cast<int16_t>(player_.y());
    next_leg(f.walk, a);
    // Nessun percorso: meglio una linea dritta che restare piantata sulla porta.
    if (f.walk.mode == Walk::None) reset_trail();
  }
  follow_at_ = {static_cast<int16_t>(a.x()), static_cast<int16_t>(a.y())};
}

void RoomScene::pick_spot(Npc& npc) {
  char prefix[24];
  const int n = std::snprintf(prefix, sizeof(prefix), "%s_spot_", npc.name);
  const gen::map::Object* spots[kMaxSpots];
  int count = 0;
  for (int i = 0; i < room_->object_count && count < kMaxSpots; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind != Kind::Spawn || std::strncmp(o.name, prefix, static_cast<std::size_t>(n)) != 0) continue;
    if (o.x == npc.actor.x() && o.y == npc.actor.y()) continue;
    spots[count++] = &o;
  }
  npc.idle_ticks = idle_ticks(lcg_next(random_));
  // Le stanze senza posti suoi la lasciano ferma: non serve ricontrollare a ogni tick.
  if (count == 0) {
    npc.idle_ticks = kIdleForever;
    return;
  }
  const auto* spot = spots[(random_ >> 16) % static_cast<uint32_t>(count)];
  npc.walk = {Walk::Wander, static_cast<int16_t>(spot->x), static_cast<int16_t>(spot->y)};
}

void RoomScene::advance_walks(bool frozen) {
  if (player_walk_.mode != Walk::None) {
    step(player_, player_walk_.leg_x, player_walk_.leg_y, kSpeed, true);
    if (player_.x() == player_walk_.leg_x && player_.y() == player_walk_.leg_y) next_leg(player_walk_, player_);
    const bool there = player_.x() == player_walk_.x && player_.y() == player_walk_.y;
    if (there) player_walk_.mode = Walk::None;
    player_.set_walking(player_walk_.mode != Walk::None);
  }
  const int px = player_.x(), py = player_.y();
  for (int i = 0; i < npc_count_; ++i) {
    Npc& npc = npcs_[i];
    Actor& a = npc.actor;
    if (npc.walk.mode == Walk::Chase) continue;  // la muove update_follower
    if (npc.walk.mode == Walk::None) {
      if (frozen || npc.follows || !shown(npc)) continue;
      if (npc.idle_ticks > 0 && npc.idle_ticks != kIdleForever) --npc.idle_ticks;
      if (npc.idle_ticks == 0) pick_spot(npc);
      continue;
    }
    if (npc.walk.mode == Walk::Wander) {
      if (frozen) continue;
      // A spasso si aspetta che Tommi si sposti, invece di passargli attraverso.
      const int ox = a.x(), oy = a.y();
      const Facing facing = a.facing();
      step(a, npc.walk.x, npc.walk.y, 2, true);
      if (feet_touch(px, py, a)) {
        a.place(ox, oy);
        a.face(facing);
        continue;
      }
    } else {
      step(a, npc.walk.leg_x, npc.walk.leg_y, kSpeed, true);
      if (a.x() == npc.walk.leg_x && a.y() == npc.walk.leg_y) next_leg(npc.walk, a);
    }
    if (a.x() == npc.walk.x && a.y() == npc.walk.y) {
      // Tornata al suo posto si gira come nella mappa, non verso dove stava camminando.
      const auto* home = npc.object;
      Facing facing;
      if (npc.walk.mode == Walk::Script && home && a.x() == home->x && a.y() == home->y &&
          parse_facing(home->facing, facing)) {
        a.face(facing);
      }
      npc.walk.mode = Walk::None;
    }
  }
}

void RoomScene::update(const Input& input) {
  if (!room_) return;
  player_.update();
  Point before[kMaxNpcs + 1];
  const int count = npc_count_;
  for (int i = 0; i < count; ++i) {
    npcs_[i].actor.update();
    before[i] = {static_cast<int16_t>(npcs_[i].actor.x()), static_cast<int16_t>(npcs_[i].actor.y())};
  }

  // Il tasto che chiude un dialogo non deve anche riaprirlo parlando di nuovo con chi hai davanti.
  const bool was_talking = dialog_.is_open() || choice_.is_open();
  if (dialog_.is_open()) {
    dialog_.update(input);
  } else if (choice_.is_open()) {
    choice_.update(input);
  }
  // Durante scene e dialoghi si muove solo chi cammina per conto di uno script.
  const bool frozen = was_talking || busy() || scenes_.transitioning();
  advance_walks(frozen);
  if (frozen) {
    if (player_walk_.mode == Walk::None) player_.set_walking(false);
  } else {
    int tx = 0, ty = 0;
    if (input.pressed(platform::BTN_A) || input.clicked(tx, ty)) interact();
    if (!busy()) {
      move_player(input);
      update_follower();
      check_exits_and_triggers();
    }
  }
  for (int i = 0; i < count && i < npc_count_; ++i) {
    Actor& a = npcs_[i].actor;
    a.set_walking(a.x() != before[i].x || a.y() != before[i].y);
  }
}

void RoomScene::draw_layer(Canvas& canvas, const uint8_t* layer) const {
  const auto& tileset = *room_->tileset;
  const int columns = room_->tileset_columns;
  for (int cy = 0; cy < gen::map::kHeight; ++cy) {
    if (!canvas.touches(cy * kTile, kTile)) continue;
    for (int cx = 0; cx < gen::map::kWidth; ++cx) {
      const int tile = layer[cy * gen::map::kWidth + cx] - 1;
      if (tile < 0) continue;
      draw_image(canvas, tileset, cx * kTile, cy * kTile,
                 {(tile % columns) * kTile, (tile / columns) * kTile, kTile, kTile});
    }
  }
}

void RoomScene::draw(Canvas& canvas) {
  canvas.fill(TFT_BLACK);
  if (!room_) return;
  draw_layer(canvas, room_->ground);
  draw_background(canvas);

  const Actor* order[kMaxNpcs + 2];
  int n = 0;
  order[n++] = &player_;
  for (int i = 0; i < npc_count_; ++i) {
    if (shown(npcs_[i])) order[n++] = &npcs_[i].actor;
  }
  // Chi ha i piedi più in basso è più vicino e va disegnato sopra.
  for (int i = 1; i < n; ++i) {
    for (int j = i; j > 0 && order[j - 1]->y() > order[j]->y(); --j) std::swap(order[j], order[j - 1]);
  }
  int depth = std::numeric_limits<int>::min();
  for (int i = 0; i < n; ++i) {
    const int next = order[i]->y() + 1;
    draw_objects(canvas, depth, next);
    order[i]->draw(canvas);
    draw_actor_overlay(canvas, *order[i]);
    depth = next;
  }
  draw_objects(canvas, depth, std::numeric_limits<int>::max());

  draw_layer(canvas, room_->over);
  draw_overlay(canvas);
  dialog_.draw(canvas);
  choice_.draw(canvas);
}

}  // namespace engine
