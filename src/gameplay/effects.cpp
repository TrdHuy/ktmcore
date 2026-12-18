#include <ktmcore/gameplay/effects.hpp>
#include <ktmcore/gameplay/geometry.hpp>
#include <algorithm>

namespace ktmcore::gameplay {
namespace {
// Advance each live record exactly once in insertion order, then compact.
template<class T, class Step>
void retire_if(std::vector<T>& jobs, Step step) {
    auto out = jobs.begin();
    for (auto it = jobs.begin(); it != jobs.end(); ++it) {
        if (step(*it)) continue;
        if (out != it) *out = std::move(*it);
        ++out;
    }
    jobs.erase(out,jobs.end());
}

constexpr double epsilon = 1e-6;
constexpr std::size_t pool_limit = 200;
std::string clip_key(int id, std::string_view phase, int direction) {
    return std::to_string(id) + "/" + std::string(phase) + "/" + std::to_string(direction);
}
int heading(Position ray) {
    return geometry::sector(geometry::bearing(ray));
}
}

void Effects::clear() {
    ++epoch_;
    cleanup_ = 0;
    clips_.clear();
    pending_.clear();
    bursts_.clear();
    motion_.clear();
    auras_.clear();
    sounds_.clear();
    voices_.clear();
}

bool Effects::pending(const std::string& key) const {
    return std::any_of(pending_.begin(),pending_.end(),[&](const auto& p){ return p.key == key; });
}

std::string Effects::request(int id, std::string_view phase, int direction) {
    auto key = clip_key(id,phase,direction);
    if (!clips_.contains(key) && !pending(key))
        pending_.push_back({key,std::string(phase),{},epoch_,id,direction});
    return key;
}

std::optional<ClipRequest> Effects::take() {
    for (auto& job : pending_) {
        if (job.busy) continue;
        job.busy = true;
        return job;
    }
    return {};
}

void Effects::complete(const ClipRequest& job, Clip clip,
                       std::optional<std::pair<std::string,Clip>> companion) {
    if (job.epoch != epoch_) return;
    std::erase_if(pending_,[&](const auto& item){ return item.key == job.key; });
    if (companion) {
        auto key = clip_key(job.id,companion->first,job.direction);
        if (!pending(key)) clips_[key] = std::move(companion->second);
    }
    clips_[job.key] = std::move(clip);
}

void Effects::burst(int id, Position point, double delay, ActorId target, const ActorPoints& points,
                    double rate, bool hidden) {
    if (rate <= 20 || hidden || !std::isfinite(delay)) return;
    if (!points.contains(target)) target = -1;
    delay = std::max(0.0,delay);
    if (target != -1) {
        for (auto it = bursts_.rbegin(); it != bursts_.rend(); ++it) {
            if (it->target != target || it->id != id || it->retire) continue;
            if (delay == 0 || it->lived+delay <= it->delay) bursts_.erase(std::next(it).base());
            else it->retire = it->lived + delay;
            break;
        }
    }
    if (bursts_.size() >= pool_limit) return;
    auto& job = bursts_.emplace_back();
    job.key = request(id,"Explode",0);
    job.id = id;
    job.delay = delay;
    job.target = target;
    job.point = point;
}

void Effects::remove(std::int64_t uid) {
    retire_if(motion_,[&](const auto& job){ return job.row.uid == uid; });
}

void Effects::spawn(Projectile row, const ActorPoints& points, double rate, bool hidden) {
    if (rate <= 20 || !std::isfinite(row.duration) || !std::isfinite(row.delay)) return;
    bool chasing = row.target != -1;
    if (chasing && !points.contains(row.target)) return;
    bool fixed = !chasing && row.start == row.end;
    if (!fixed || row.uid != -1) remove(row.uid);
    if (hidden || (chasing && row.speed <= 10) || motion_.size() >= pool_limit) return;
    auto& job = motion_.emplace_back();
    job.still = fixed || (!chasing && row.speed <= 0);
    auto destination = points.contains(row.target) ? points.at(row.target) : row.end;
    job.direction = job.still ? 0 : heading(destination-row.start);
    if (!fixed) row.duration = 20;
    if (job.still && !row.loop) row.duration = .5;
    else if (!chasing && !job.still)
        row.duration = std::clamp((row.start-row.end).length()/row.speed,.1,20.);
    if (job.still) row.end = row.start;
    job.row = row;
    job.point = row.start;
    job.elapsed = -std::max(0.,row.delay);
    job.key = request(row.effect,"Fly",job.direction);
}

void Effects::change(Moving& job, bool fading, int direction) {
    job.key = request(job.row.effect,fading ? "FadeOut" : "Fly",direction);
    job.direction = direction;
    job.fading = fading;
    job.first = false;
    job.age = 0;
    job.slot = -1;
}

bool Effects::move(Moving& job, double dt, const ActorPoints& points) {
    if (job.fading) return true;
    auto& row = job.row;
    if (row.target != -1) {
        if (!points.contains(row.target)) return false;
        auto target = points.at(row.target);
        auto direction = heading(target-row.start);
        if (direction != job.direction) change(job,false,direction);
        auto ray = target-job.point;
        auto length = ray.length(), distance = float(dt*row.speed);
        job.point = length <= distance || length < 1e-5f ? target :
                    job.point + Position{ray.x/length,ray.y/length}*distance;
        return (job.point-target).length() > 10;
    }
    float height = 0;
    if (job.still) {
        if (pending(job.key)) return true;
        const auto& clip = clips_.at(job.key);
        height = clip.height > 10 ? float(clip.height-10) : 0;
        if (height > 0) row.duration = clip.lifetime/18.0;
    }
    if (!job.still || height > 0) {
        if (row.duration > 0 && job.elapsed <= row.duration) {
            auto origin = row.start + Position{0,height};
            job.point = origin + (row.end-origin)*float(job.elapsed/row.duration);
            return true;
        }
        if (!job.still) return false;
    } else if (job.elapsed < row.duration) return true;
    job.point = row.end;
    change(job,true,0);
    return true;
}

void Effects::cue(Animation& job, const Clip& clip, int slot) {
    if (slot == 0 && !job.first && !clip.sound.empty()) sounds_[clip.name] = clip.sound;
    job.first = slot == 0;
}

bool Effects::play(Moving& job, double dt, std::vector<EffectFrame>& output) {
    if (!pending(job.key)) {
        const auto& clip = clips_.at(job.key);
        auto index = job.sample(clip.count,job.row.loop && !job.fading,dt,.5);
        if (index >= 0) {
            if (job.slot < 0) job.first = false;
            else cue(job,clip,index);
            job.visible = clip.handle;
            job.index = index;
        } else if (job.fading) return false;
    }
    if (job.visible) output.push_back(job.frame(job.point,*job.visible,job.index));
    return true;
}

std::vector<EffectFrame> Effects::advance(double dt, const ActorPoints& points,
                                           std::span<const std::uint8_t> zones, int side) {
    cleanup_ += dt;
    std::erase_if(bursts_,[](const auto& job) {
        return job.retire && float(job.lived) >= float(*job.retire);
    });
    for (auto& job : bursts_) job.lived += dt;
    for (auto& job : motion_) job.lived += dt;
    if (cleanup_+epsilon >= 1) {
        cleanup_ = 0;
        std::erase_if(motion_,[](const auto& job) {
            return job.row.uid != -1 && job.lived+epsilon >= (job.row.ground ? 30 : 5);
        });
        std::erase_if(bursts_,[](const auto& job) { return job.target != -1 && job.lived+epsilon >= 3; });
    }
    sounds_.clear();
    std::erase_if(voices_,[&](const auto& key) {
        auto it = clips_.find(key);
        if (it == clips_.end()) return false;
        auto& clip = it->second;
        if (!clip.sound.empty()) sounds_[clip.name] = clip.sound;
        return true;
    });
    std::vector<EffectFrame> output;
    retire_if(bursts_,[&](Explosion& job) {
        if (points.contains(job.target)) job.point = points.at(job.target);
        job.terrain(job.point,dt,zones,side);
        if (job.delay > 0) {
            if (float(job.lived-dt) < float(job.delay)) return false;
            job.delay = 0;
        }
        if (pending(job.key)) return false;
        const auto& clip = clips_.at(job.key);
        if (job.age+epsilon >= .5) return true;
        auto slot = job.sample(clip.count,false,dt,.5);
        if (slot < 0) return true;
        cue(job,clip,slot);
        output.push_back(job.frame(job.point,clip.handle,slot));
        return false;
    });
    retire_if(motion_,[&](Moving& job) {
        if (job.elapsed < 0) {
            job.elapsed = std::min(0.,job.elapsed+dt);
            job.terrain(job.point,dt,zones,side);
            return false;
        }
        if (!move(job,dt,points)) return true;
        job.terrain(job.point,dt,zones,side);
        if (!play(job,dt,output)) return true;
        job.elapsed += dt;
        return false;
    });
    return output;
}

std::vector<Effects::Aura>::iterator Effects::find_aura(ActorId owner, int effect) {
    return std::find_if(auras_.begin(),auras_.end(),[&](const Aura& job) {
        return job.owner == owner && job.effect == effect;
    });
}

void Effects::monster_rank(ActorId owner, int kind, double rate) {
    switch (kind) {
        case 1: aura(owner,72,0,-1,true,0,rate); break;
        case 2: case 4: aura(owner,73,0,-1,true,0,rate); break;
        case 3: case 7: aura(owner,74,0,-1,true,0,rate); break;
    }
}

void Effects::aura(ActorId owner, int effect, std::int64_t start, std::int64_t duration,
                   bool add, std::int64_t now, double rate) {
    auto it = find_aura(owner,effect);
    if (it != auras_.end()) auras_.erase(it);
    if (!add || rate <= 20 || auras_.size() >= pool_limit) return;
    auto& job = auras_.emplace_back();
    job.key = request(effect,"Aura",0);
    job.owner = owner;
    job.effect = effect;
    if (duration != -1)
        job.time = std::max(0., (double(start)-double(now)+double(duration))/1000.);
}

void Effects::duel(ActorId winner, ActorId opponent, ActorId local, const ActorPoints& players,
                   double rate) {
    if (winner == -1 || local <= 0 || rate <= 20) return;
    for (auto owner : {local,opponent}) {
        if (owner != local && !players.contains(owner)) continue;
        bool won = (owner == local) == (winner == local);
        auto effect = won ? 62 : 63;
        decorate(owner,effect,rate);
        auto it = find_aura(owner,effect);
        if (it != auras_.end() && !it->duel_age) it->duel_age = 0;
    }
}

bool Effects::advance_aura_timer(double& remaining, double dt, bool dead, bool due) {
    if (!(remaining >= 0)) return false;
    remaining = std::max(0., remaining - dt);
    return remaining <= epsilon && !dead && due;
}

std::vector<Overlay> Effects::overlays(const ActorPoints& points, bool hidden, double dt,
                                       bool hide_cast, const std::unordered_map<ActorId,float>& owners,
                                       const ActorPoints& dead, std::optional<std::span<const ActorId>> turns) {
    std::vector<Overlay> output;
    retire_if(auras_,[&](Aura& job) {
        if (!points.contains(job.owner) && !dead.contains(job.owner)) return true;
        if (job.time >= 0) {
            const bool due = !turns || (job.time-dt <= epsilon && std::find(turns->begin(),turns->end(),job.owner)!=turns->end());
            if (advance_aura_timer(job.time,dt,dead.contains(job.owner),due)) return true;
        }
        if (job.restart) {
            job.restart = false;
            return false;
        }
        if (job.duel_age) {
            if (float(*job.duel_age) >= 5) return true;
            *job.duel_age += dt;
        }
        if (pending(job.key)) return false;
        const auto& clip = clips_.at(job.key);
        if (!clip.count) return true;
        if (job.queued && !clip.loop) {
            if (!*job.queued) return true;
            static_cast<EffectState&>(job) = {};
            job.time = -1;
            job.cast = true;
            job.monster = job.queued_monster;
            job.duel_age.reset();
        }
        job.queued.reset();
        float alpha = owners.contains(job.owner) ? owners.at(job.owner) : 1;
        if (!job.attached(dt,job.cast ? hide_cast : hidden,alpha)) return false;
        auto slot = job.sample(clip.count,clip.loop && !job.monster,dt);
        if (slot < 0) return true;
        auto point = points.contains(job.owner) ? points.at(job.owner) : dead.at(job.owner);
        output.push_back({job.owner,job.frame(point,clip.handle,slot,clip.ground)});
        return false;
    });
    return output;
}

void Effects::cast(ActorId owner, int effect, std::string_view male, std::string_view female,
                   int sex, double rate, bool hidden) {
    if (!hidden) decorate(owner,effect,rate,sex == -1);
    if (rate <= 20 || (sex != 0 && sex != 1)) return;
    std::string name(sex == 0 ? male : female);
    if (name.empty()) return;
    auto key = "Cast/" + name;
    if (!clips_.contains(key) && !pending(key))
        pending_.push_back({key,"Cast",name,epoch_});
    if (std::find(voices_.begin(),voices_.end(),key) == voices_.end()) voices_.push_back(key);
}

void Effects::decorate(ActorId owner, int effect, double rate, bool monster) {
    if (owner <= 0 || effect <= 0) return;
    auto it = find_aura(owner,effect);
    bool restart = it != auras_.end();
    if (restart) {
        if (!it->monster) {
            if (pending(it->key)) {
                it->queued = rate > 20;
                it->queued_monster = monster;
                return;
            }
            if (clips_.at(it->key).loop) return;
        }
        auras_.erase(it);
    }
    if (rate <= 20 || auras_.size() >= pool_limit) return;
    auto& job = auras_.emplace_back();
    job.key = request(effect,"Aura",0);
    job.cast = true;
    job.monster = monster;
    job.restart = restart;
    job.owner = owner;
    job.effect = effect;
}

void Effects::clear_owner(ActorId owner) {
    std::erase_if(auras_,[owner](const Aura& job){ return job.owner == owner; });
}

void Effects::recover_buffs(ActorId owner, std::span<const VisualBuff> buffs,
                            const std::unordered_map<int,int>& effects, std::int64_t now, double rate) {
    if (owner <= 0) return;
    for (auto buff : buffs) {
        auto it = effects.find(buff.skill);
        if (it != effects.end() && it->second > 0 &&
            (buff.duration == -1 || double(buff.start)+double(buff.duration) > double(now)))
            aura(owner,it->second,buff.start,buff.duration,true,now,rate);
    }
}
} // namespace ktmcore::gameplay
