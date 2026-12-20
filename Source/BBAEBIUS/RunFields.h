#pragma once
#include "ArmoryVisit.h"

namespace Sand {
// On-disk order for BBRS v1. Enumerate game values explicitly, never memory
// images. Sockets, callbacks, level-owned pointers, input, audio impulses and
// dust are deliberately runtime-only. Append a migration before reordering.
struct RunFields {
    template<class S> static void fields(S& io,ArenaStory::Entry& v){
        io(v.enabled,v.moving,v.entered,v.clock,v.lift,v.outside,v.links,v.impacts);
    }
    template<class S> static void fields(S& io,Encounter& v){
        io(v.stage,v.bout,v.rank,v.school,v.venue,v.prestige);
    }
    template<class S> static void fields(S& io,Armorer& v){
        io(v.masks,v.models,v.gold,v.earned,v.selected,v.mace,v.denied,v.paidBout,v.boughtBout,v.weapon);
        io(v.levels);
    }
    template<class S> static void fields(S& io,CampaignKit& v){
        io(v.hand,v.coat,v.board,v.helm);
    }
    template<class S> static void fields(S& io,ReadOpponent::Advice& v){
        io(v.tactic,v.move,v.zone,v.defense);
    }
    template<class S> static void fields(S& io,ReadOpponent& v){
        io(v.recent,v.prediction,v.count,v.own,v.other,v.initialSeed,v.randomState,v.lastTime);
        io(v.nextAllowed,v.evidence,v.roll,v.consumed);
    }
    template<class S> static void fields(S& io,Hemorrhage& v){
        io(v.deep,v.shallow,v.secondsLeft,v.recordedBleed);
    }
    template<class S> static void fields(S& io,HeadImpactClock& v){
        io(v.bout,v.lastContact,v.phase,v.remaining,v.stagger);
    }
    template<class S> static void fields(S& io,ActionTravel::Point& v){
        io(v.x,v.y,v.z);
    }
    template<class S> static void fields(S& io,ActionTravel& v){
        io(v.phase,v.v,v.elapsed,v.distance,v.low,v.recovery,v.leg,v.heldCtrl,v.heldJump,v.scraped);
    }
    template<class S> static void fields(S& io,CombatStep::Pose& v){
        io(v.duck,v.slide,v.jump,v.land,v.right,v.cower);
    }
    template<class S> static void fields(S& io,CombatStep& v){
        io(v.action,v.phase,v.pose,v.height,v.raw,v.duck,v.lead,v.landed,v.abrasions);
    }
    template<class S> static void fields(S& io,DuelNerve& v){
        io(v.temper,v.move,v.changes,v.rank,v.side,v.burst,v.fear,v.heat,v.age,v.duration,v.quiet);
        io(v.recent,v.delay,v.lastRange,v.closing,v.limit,v.challenge,v.breather,v.folded,v.loss);
        io(v.cornered);
    }
    template<class S> static void fields(S& io,V& v){
        io(v.x,v.y,v.z);
    }
    template<class S> static void fields(S& io,GearStress::Board::Spot& v){
        io(v.x,v.y,v.wear);
    }
    template<class S> static void fields(S& io,GearStress::Board& v){
        io(v.sites,v.joints,v.sectors);
    }
    template<class S> static void fields(S& io,GearStress& v){
        io(v.bout,v.owner,v.weaponId,v.shieldId,v.weaponWear,v.shieldWear,v.weaponBroken,v.shieldBroken);
        io(v.lastSwing,v.targets,v.count,v.board);
    }
    template<class S> static void fields(S& io,Contact& v){
        io(v.time,v.blade,v.velocity,v.closing,v.zone,v.bone,v.right,v.foot,v.shield,v.point,v.normal);
        io(v.relative,v.along,v.plane);
    }
    template<class S> static void fields(S& io,CutPlane& v){
        io(v.bone,v.along,v.normal);
    }
    template<class S> static void fields(S& io,Trauma& v){
        io(v.ending,v.kind,v.evidence,v.strain,v.grip,v.limp,v.dizzy,v.fatigue,v.shock,v.fallTime);
        io(v.contact,v.settle,v.rise,v.low,v.orientation,v.sequence,v.impulse,v.arrival,v.kick);
    }
    template<class S> static void fields(S& io,Fighter::Touch& v){
        io(v.serial,v.zone,v.action,v.right,v.foot,v.detached,v.guarded,v.parried,v.finalBlow,v.straw);
        io(v.depth,v.load,v.protection,v.incoming,v.measured);
    }
    template<class S> static void fields(S& io,Fighter::Evasion& v){
        io(v.duration,v.elapsed,v.window,v.carry,v.drift,v.velocity,v.roll);
    }
    template<class S> static void fields(S& io,Fighter::SaddleAim& v){
        io(v.lateral,v.high);
    }
    template<class S> static void fields(S& io,Fighter& v){
        io(v.school,v.fittings,v.rank,v.slot,v.throwing,v.throwWait,v.finisher,v.shieldDelay,v.armPain);
        io(v.hitAge,v.rightArmInjury,v.lastSide,v.touches,v.cuts,v.touchSerial,v.bleedRight,v.gear,v.armorDamage);
        io(v.bareHead,v.issuedPrimary,v.issuedBoard,v.issuedGrip,v.issuedForm,v.issuedShield);
        io(v.rightArmLost,v.rightLegFirst,v.leftGrip,v.passing,v.passFromLeft,v.riposte,v.returnDenied);
        io(v.passPhase,v.rightDelay,v.followLine,v.followCharge,v.returnRay,v.trauma,v.wounds,v.headClock);
        io(v.bluntContact,v.posture,v.scrapeTime,v.lastScrapedSide,v.launch,v.skill,v.collapse,v.ankle);
        io(v.rightFoot,v.grounded,v.p,v.face,v.dashDir,v.stride,v.hp,v.maxHp,v.guard,v.breath,v.armor);
        io(v.power,v.bleed,v.lung,v.stun,v.broken,v.slow,v.winded,v.locked,v.root,v.knock,v.flash,v.dodge);
        io(v.charging,v.swing,v.wind,v.force,v.cool,v.step,v.speed,v.fall,v.evade,v.injury,v.warmth,v.hop);
        io(v.drip,v.headLost,v.legLost,v.bothLegsLost,v.mounted,v.remainingLegInjury,v.recoil,v.parry);
        io(v.lastZone,v.bleedingZone,v.push,v.cut,v.chamber,v.swingSerial,v.resolvedSwing,v.edgeDriven);
        io(v.edgeClosed,v.target,v.move,v.weapon,v.held,v.block,v.severed,v.guardZone,v.saddleAim);
        io(v.maceHeld);
    }
    template<class S> static void fields(S& io,ImpactLook& v){
        io(v.zone,v.drops,v.depth,v.scale,v.scatter,v.separated);
    }
    template<class S> static void fields(S& io,Dice& v){
        io(v.seed);
    }
    template<class S> static void fields(S& io,Climate& v){
        io(v.random,v.sky,v.forced,v.rain,v.snow,v.water,v.ice,v.next,v.bolt,v.thunder,v.impact,v.struck);
        io(v.freshBolt);
    }
    template<class S> static void fields(S& io,Game::Pair& v){
        io(v.ally,v.rival,v.allyThink,v.rivalThink,v.challengesRider);
    }
    template<class S> static void fields(S& io,Relic& v){
        io(v.active,v.p,v.v,v.axis,v.pitch,v.spin,v.floor);
    }
    template<class S> static void fields(S& io,Game::ImpactSite& v){
        io(v.point,v.bout,v.serial,v.strength);
    }
    template<class S> static void fields(S& io,Game::FallStamp& v){
        io(v.bout,v.sequence);
    }
    template<class S> static void fields(S& io,Game::RivalStudy::Exchange& v){
        io(v.dealt,v.received,v.blocked,v.missed,v.opponentMissed);
    }
    template<class S> static void fields(S& io,Game::RivalStudy::Footwork& v){
        io(v.drawUntil,v.returnUntil,v.next,v.limit,v.closing);
    }
    template<class S> static void fields(S& io,Game::RivalStudy& v){
        io(v.reader,v.events,v.tendency,v.spacing,v.feint,v.feet);
    }
    template<class S> static void fields(S& io,Game::Missile& v){
        io(v.type,v.p,v.start,v.goal,v.time,v.flight,v.finisher);
    }
    template<class S> static void fields(S& io,Game::TrialState& v){
        io(v.pending,v.active,v.answered,v.discipline,v.through);
    }
    template<class S> static void fields(S& io,Game::Practice& v){
        io(v.random,v.observed,v.lastMove,v.lastZone,v.repeats,v.denied,v.own,v.other,v.lastStrike);
        io(v.interval,v.readAt,v.guardTime,v.answerUntil,v.nextStep,v.nextFeint,v.nextEvade,v.side,v.roll);
        io(v.replied,v.evadeBeat,v.watched,v.chain,v.line,v.predict,v.tempo,v.recover);
    }
    template<class S> static void fields(S& io,Game::MountPose& v){
        io(v.center,v.front,v.time,v.bout);
    }
    template<class S> static void fields(S& io,Game::FootTurn& v){
        io(v.basis,v.rate);
    }
    template<class S> static void fields(S& io,Game::MountState& v){
        io(v.hits,v.fled,v.touching,v.startled,v.snare,v.brake,v.escapeAge,v.escapeSpeed,v.intent);
        io(v.refuge);
    }
    template<class S> static void fields(S& io,Game::Circuit& v){
        io(v.bill,v.bounty,v.paid,v.hits,v.deadline,v.chainTime,v.flashUntil,v.lastSlot,v.lastAction);
        io(v.lastZone,v.chain,v.rider);
    }
    template<class S> static void fields(S& io,Game& v){
        io(v.series,v.card,v.lanes,v.squadShields,v.impactSites,v.study,v.missile,v.exposedFor,v.handOver);
        io(v.focusChanges,v.extendedStory,v.trials,v.trialBonus,v.circuitBase,v.practice,v.rimPose);
        io(v.climate,v.drift,v.entry,v.requestEntry,v.a,v.b,v.rng,v.purse,v.level,v.phase,v.upgrades);
        io(v.time,v.wait,v.think,v.cheer,v.shake,v.impact,v.orbit,v.frame,v.yaw,v.elevation,v.elapsed);
        io(v.perfect,v.hits,v.parries,v.boutId,v.hurtHero,v.hurtRival,v.roundParries,v.effects);
        io(v.lastContact,v.endless,v.veteran,v.exposed,v.readCooldown,v.countered,v.opening,v.playerView);
        io(v.firstView,v.focused,v.field,v.travel,v.footTurn,v.dashBuild,v.engage,v.roundTime,v.mount);
        io(v.opposing,v.enemyPark,v.enemyYaw,v.passSide,v.passTime,v.enemyRest,v.circuit,v.mountDelay);
        io(v.parked,v.horseYaw,v.parkedHorse,v.debris,v.lastGearId,v.nerve,v.seenSelf,v.seenOther);
        io(v.watchedSlot,v.escapeLine,v.fallStamps);
    }
    template<class S> static void fields(S& io,Shop::Visit& v){
        io(v.stage,v.position,v.yaw,v.pitch,v.pace,v.bob,v.age,v.elapsed,v.blend,v.reach,v.push,v.lift);
        io(v.drawBack,v.display,v.wanted,v.sold,v.seen,v.catalog,v.rack,v.rackMask,v.rackId,v.form);
        io(v.pendingForm,v.shown,v.rackPan,v.rackX,v.bout,v.lodging,v.rested,v.departed,v.steering);
        io(v.steerTime);
    }
    static bool sane(const GearStress& gear){return gear.count>=0&&gear.count<=16;}
    static bool sane(const Game& g){
        return g.study.reader.count>=0&&g.study.reader.count<=ReadOpponent::Capacity;
    }
};
} // namespace Sand
