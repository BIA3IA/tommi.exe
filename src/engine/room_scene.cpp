#include "room_scene.h"

#include <cstdio>
#include <cstring>

#include "image.h"

namespace engine {

namespace {

using gen::map::Kind;
using gen::map::kTile;

// Ingombro dei piedi: abbastanza piccolo da passare in un corridoio largo un tile.
constexpr int kFeetHalfW = 10;
constexpr int kFeetH = 10;
constexpr int kNpcHalfW = 14;
constexpr int kNpcH = 12;

bool inside(const gen::map::Object& o, int x, int y) {
  return x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h;
}

bool overlaps(int ax0, int ay0, int ax1, int ay1, int bx0, int by0, int bx1, int by1) {
  return ax0 < bx1 && bx0 < ax1 && ay0 < by1 && by0 < ay1;
}

Facing opposite(Facing f) { return static_cast<Facing>((static_cast<int>(f) + 2) % 4); }

}  // namespace

RoomScene::RoomScene(SceneManager& scenes, const gen::img::Image& player, const gen::img::Image* follower)
    : scenes_(scenes) {
  player_.setup(&player);
  follower_.setup(follower);
  has_follower_ = follower != nullptr;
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

  const gen::map::Object* spawn = nullptr;
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind == Kind::Spawn && std::strcmp(o.name, spawn_name) == 0) spawn = &o;
  }
  const int x = spawn ? spawn->x : gen::map::kWidth * kTile / 2;
  const int y = spawn ? spawn->y : gen::map::kHeight * kTile / 2;
  player_.place(x, y);
  player_.set_walking(false);
  follower_.place(x, y);
  for (int i = 0; i < kTrail; ++i) {
    trail_x_[i] = static_cast<int16_t>(x);
    trail_y_[i] = static_cast<int16_t>(y);
  }

  npc_count_ = 0;
  for (int i = 0; i < room_->object_count && npc_count_ < kMaxNpcs; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind != Kind::Npc) continue;
    char sheet_name[40];
    std::snprintf(sheet_name, sizeof(sheet_name), "sprites/%s", o.actor);
    const gen::img::Image* sheet = gen::img::find(sheet_name);
    if (!sheet) continue;
    Npc& npc = npcs_[npc_count_++];
    npc.object = &o;
    npc.actor.setup(sheet);
    npc.actor.place(o.x, o.y);
    Facing facing = Facing::Down;
    parse_facing(o.facing, facing);
    npc.actor.face(facing);
  }
  triggers_inside_ = 0;
  return true;
}

void RoomScene::say(const DialogBox::Line& line) {
  dialog_.set_on_top(player_.y() > 200);
  dialog_.open(line);
}

bool RoomScene::visible(const gen::map::Object& o) const { return !o.condition || condition(o.condition); }

bool RoomScene::blocked(int x, int y) const {
  const int x0 = x - kFeetHalfW, x1 = x + kFeetHalfW, y0 = y - kFeetH, y1 = y;
  if (x0 < 0 || y0 < 0 || x1 > gen::map::kWidth * kTile || y1 > gen::map::kHeight * kTile) return true;

  for (int cy = y0 / kTile; cy <= (y1 - 1) / kTile; ++cy) {
    for (int cx = x0 / kTile; cx <= (x1 - 1) / kTile; ++cx) {
      if (room_->solid[cy * gen::map::kWidth + cx]) return true;
    }
  }
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind == Kind::Wall && overlaps(x0, y0, x1, y1, o.x, o.y, o.x + o.w, o.y + o.h)) return true;
  }
  for (int i = 0; i < npc_count_; ++i) {
    const Actor& a = npcs_[i].actor;
    if (!visible(*npcs_[i].object)) continue;
    if (overlaps(x0, y0, x1, y1, a.x() - kNpcHalfW, a.y() - kNpcH, a.x() + kNpcHalfW, a.y())) return true;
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

  if (dy != 0) player_.face(dy < 0 ? Facing::Up : Facing::Down);
  if (dx != 0) player_.face(dx < 0 ? Facing::Left : Facing::Right);

  // Un asse alla volta: contro un muro si scivola lungo il bordo invece di fermarsi.
  int x = player_.x();
  int y = player_.y();
  if (dx != 0 && !blocked(x + dx, y)) x += dx;
  if (dy != 0 && !blocked(x, y + dy)) y += dy;
  const bool moved = x != player_.x() || y != player_.y();
  player_.place(x, y);
  player_.set_walking(dx != 0 || dy != 0);
  move_follower(moved);
}

void RoomScene::move_follower(bool player_moved) {
  if (!has_follower_ || !player_moved) {
    follower_.set_walking(false);
    return;
  }
  // Il gatto ripercorre la scia di Tommi con qualche passo di ritardo.
  trail_x_[trail_head_] = static_cast<int16_t>(player_.x());
  trail_y_[trail_head_] = static_cast<int16_t>(player_.y());
  trail_head_ = (trail_head_ + 1) % kTrail;
  const int tx = trail_x_[trail_head_];
  const int ty = trail_y_[trail_head_];
  const int dx = tx - follower_.x();
  const int dy = ty - follower_.y();
  if (dx != 0 || dy != 0) {
    if ((dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy)) {
      follower_.face(dx < 0 ? Facing::Left : Facing::Right);
    } else {
      follower_.face(dy < 0 ? Facing::Up : Facing::Down);
    }
  }
  follower_.place(tx, ty);
  follower_.set_walking(true);
}

void RoomScene::interact() {
  int px = player_.x();
  int py = player_.y() - 6;
  switch (player_.facing()) {
    case Facing::Down: py += 22; break;
    case Facing::Up: py -= 22; break;
    case Facing::Left: px -= 24; break;
    case Facing::Right: px += 24; break;
  }

  for (int i = 0; i < npc_count_; ++i) {
    Npc& npc = npcs_[i];
    if (!visible(*npc.object)) continue;
    const Actor& a = npc.actor;
    if (px >= a.x() - 18 && px < a.x() + 18 && py >= a.y() - 44 && py < a.y() + 4) {
      npc.actor.face(opposite(player_.facing()));
      on_script(npc.object->script);
      return;
    }
  }
  for (int i = 0; i < room_->object_count; ++i) {
    const auto& o = room_->objects[i];
    if (o.kind == Kind::Interact && visible(o) && inside(o, px, py)) {
      on_script(o.script);
      return;
    }
  }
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
    const uint32_t bit = 1u << (i % 32);
    const bool was_in = triggers_inside_ & bit;
    triggers_inside_ = in ? (triggers_inside_ | bit) : (triggers_inside_ & ~bit);
    if (in && !was_in && !(o.once && (triggers_fired_ & bit))) {
      triggers_fired_ |= bit;
      on_script(o.script);
      return;
    }
  }
}

void RoomScene::update(const Input& input) {
  if (!room_) return;
  player_.update();
  follower_.update();
  for (int i = 0; i < npc_count_; ++i) npcs_[i].actor.update();

  // Il tasto che chiude un dialogo non deve anche riaprirlo parlando di nuovo con chi hai davanti.
  const bool was_talking = dialog_.is_open();
  if (was_talking) dialog_.update(input);
  if (was_talking || busy() || scenes_.transitioning()) {
    player_.set_walking(false);
    follower_.set_walking(false);
    return;
  }
  if (input.pressed(platform::BTN_A)) {
    interact();
    if (busy()) return;
  }
  move_player(input);
  check_exits_and_triggers();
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

  const Actor* order[kMaxNpcs + 2];
  int n = 0;
  order[n++] = &player_;
  if (has_follower_) order[n++] = &follower_;
  for (int i = 0; i < npc_count_; ++i) {
    if (visible(*npcs_[i].object)) order[n++] = &npcs_[i].actor;
  }
  // Chi ha i piedi più in basso è più vicino e va disegnato sopra.
  for (int i = 1; i < n; ++i) {
    for (int j = i; j > 0 && order[j - 1]->y() > order[j]->y(); --j) {
      const Actor* t = order[j];
      order[j] = order[j - 1];
      order[j - 1] = t;
    }
  }
  for (int i = 0; i < n; ++i) order[i]->draw(canvas);

  draw_layer(canvas, room_->over);
  dialog_.draw(canvas);
}

}  // namespace engine
