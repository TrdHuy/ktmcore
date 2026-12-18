#include <ktmcore/gameplay/character_travel.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
void CharacterTravel::stop_trail() {
    if (trail && on_trail) on_trail(TrailEvent::clear,0);
    trail = false;
}

void CharacterTravel::reset_view() {
    waiting = false;
    sampled_slot = -1;
    sampled_layer.clear();
    sampled_pose.clear();
    next_frame = 0;
    finished = false;
}

void CharacterTravel::cancel() {
    reset_view();
    stop_trail();
    seated = flying = blink = dragged = false;
    pending_.clear();
    lift = elapsed = age = 0;
    frames = 0;
}

bool CharacterTravel::receive(Flight event, Position point, Motion& motion, bool show_trail) {
    if (!std::isfinite(event.point.x) || !std::isfinite(event.point.y) ||
        !std::isfinite(event.duration)) return false;
    if (flying) cancel();
    if (event.point == point) return false;
    cancel();
    start = point;
    destination = event.point;
    duration = std::max(0.0,event.duration);
    flying = true;
    blink = event.blink;
    dragged = event.dragged;
    trail = show_trail;
    if (trail && on_trail) on_trail(TrailEvent::start,0);
    auto direction = destination - point;
    auto length = direction.length();
    if (length) direction = {direction.x/length,direction.y/length};
    motion.facing = Motion::heading(direction);
    motion.cancel();
    motion.held = false;
    return true;
}

bool CharacterTravel::receive(Posture event, Motion& motion) {
    if (event.posture != sit) {
        if ((event.posture == walk || event.posture == run) && !motion.path.empty())
            motion.walking = event.posture == walk;
        return false;
    }
    pending_.push_back({0.2,event.point,event.direction});
    motion.cancel();
    motion.held = false;
    return true;
}

Position CharacterTravel::advance(Position point, Motion& motion, double dt, bool paused) {
    if (flying) {
        elapsed += dt;
        ++frames;
        if (elapsed >= duration || std::abs(elapsed-duration) < 1e-5 * std::max(1.0, std::abs(elapsed))) {
            cancel();
            return destination;
        }
        if (trail && on_trail) on_trail(TrailEvent::advance,dt);
        if ((blink || frames > 3) && !paused) age += dt;
        auto fraction = elapsed/duration;
        lift = blink ? 0 : std::min(150.0,(start-destination).length()*0.5) *
                           (1-std::abs(2*fraction-1));
        auto next = start + (destination-start)*float(fraction);
        if (auto rounded = next.truncate()) return Position::from(*rounded);
        return point;
    }
    if (seated && !paused && !finished) age += dt;
    for (auto& job : pending_) job.time -= dt;
    while (!pending_.empty() && pending_.front().time <= 1e-6) {
        auto job = pending_.front();
        pending_.pop_front();
        motion.facing = (job.direction%8+8)%8;
        point = job.point;
        if (!seated) {
            seated = true;
            age = 0;
        }
    }
    return point;
}

std::string_view CharacterTravel::action() const {
    if (blink) return dragged ? "Wound" : "RunAttack";
    return flying ? "Jump" : (seated ? "Sit" : "");
}

std::optional<int> CharacterTravel::sample(int pose_count, std::string_view key) {
    if (pose_count <= 0 || (flying && !blink && frames < 3) || (!seated && !flying))
        return std::nullopt;
    auto interval = (flying ? duration : 1.0)/pose_count;
    if (sampled_slot < 0 || sampled_layer != key) {
        sampled_layer = key;
        sampled_slot = 0;
        ++playback;
        next_frame = age + interval;
        finished = false;
    } else if (!finished && age+1e-6 >= next_frame) {
        if (sampled_slot+1 < pose_count) {
            ++sampled_slot;
            next_frame = age + interval;
        } else finished = true;
    }
    return std::min(sampled_slot,pose_count-1);
}
} // namespace ktmcore::gameplay
