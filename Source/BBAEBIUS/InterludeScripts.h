#pragma once

namespace Sand {
// Stage scripts for the pages between bouts. Read by Interlude::parse.
struct InterludeScripts {
    static constexpr const char* wake=R"stage(stage cell
length 7
actor lead hero
prop urn urn
lamp fill open
sun.at 0 -80 42
sun.power 0 19 6200 0.7 3.2
sky.power 0 0.28 0.08
air.fog 0 0.014 0 1.2
air.tint 0 7600 0.006
look.con 0 1.12
look.ev 0 2.75
dust.rate 0 36
set.wind 0 0.04 -0.03 0
dust.tint 0 0.8 0.8 0.75
lead.at 0 0.7 0.36 0.05
lead.yaw 0 200
lead.play 0 wake 0.9 0.9
lead.blink 0 1 | 1.1 1 | 1.35 0.2 | 1.6 0.9 | 2.1 0
lead.brow 0 0.5
urn.at 0 1.55 -0.42 0
fill.at 0 -1.6 -1.2 1.2
fill.power 0 95 7800 50 620
cam.eye 0 -1.35 -1.35 0.55 | 7 -1.15 -1.25 0.78
cam.aim 0 0.7 0.3 0.34 | 7 0.62 0.28 0.76
cam.lens 0 46
cam.focus 0 0 2.8
cam.hand 0 0.8 0.6
)stage";
    static constexpr const char* urn=R"stage(stage cell
length 6
actor lead hero
prop stool stool
prop urn urn
lamp fill open
sun.at 0 -80 42
sun.power 0 19 6200 0.7 3.2
sky.power 0 0.28 0.08
air.fog 0 0.014 0 1.2
air.tint 0 7600 0.006
look.con 0 1.12
look.ev 0 2.55
dust.rate 0 36
set.wind 0 0.04 -0.03 0
dust.tint 0 0.8 0.8 0.75
stool.at 0 0.1 0.55 0
urn.at 0 0.1 0.55 0.44
lead.at 0 -0.62 0.5 0
lead.yaw 0 4
lead.play 0 gather 1.9 0.12
lead.neck 0 -10 0 0 | 3 -15 0 0 | 6 -8 0 0
lead.spine 0 -12 0 0
lead.brow 0 0.35
lead.cheek 0 0 | 2.6 0.1 | 3.6 0.6
lead.holdr 0 -0.14 0.7 0.62 1 | 1.1 -0.03 0.66 0.6 1 | 4.4 -0.03 0.66 0.6 1 | 5.4 -0.16 0.72 0.58 1
lead.palmr 0 -70 -20 0 1
lead.holdl 0 -0.05 0.4 0.56 1 | 6 -0.05 0.4 0.56 1
lead.palml 0 -70 30 0 1
lead.grip 0 0.25 0.4
lead.jaw 0 0 | 0.9 0 | 1 0.3 | 1.2 0.05 | 1.4 0.3 | 1.7 0.05 | 2 0.25 | 2.3 0.3 | 2.6 0 | 3 0.3 | 3.3 0.1 | 3.6 0.35 | 4 0.05 | 4.2 0
fill.at 0 1.5 -0.9 1.1
fill.power 0 90 7200 50 560
cam.eye 0 1.38 -0.95 0.6 | 6 1.22 -0.84 0.62
cam.aim 0 -0.2 0.52 0.74
cam.lens 0 40
cam.focus 0 -0.05 2.6
cam.hand 0 0.7 0.6
)stage";
    static constexpr const char* hands=R"stage(stage hearth
length 6
actor lead hero plain
actor gran elder lying
prop wool blanket
prop candle candle
prop flame flame
prop stool stool
lamp wick open
lamp fill open
sun.at 0 -100 20
sun.power 0 16 4700 0.8 2.4
sky.power 0 0.35 0.12
air.fog 0 0.025 0 1.2
air.tint 0 5200 0.012
look.ev 0 2
dust.rate 0 30
set.wind 0 0.03 -0.02 0
dust.tint 0 0.9 0.75 0.5
gran.at 0 -0.52 1.08 0.6
gran.tip 0 -90
gran.yaw 0 180
gran.play 0 idle 0 0.4
gran.breath 0 1.6 0.22
gran.holdl 0 0.26 1.26 0.6 1
gran.neck 0 16 0 0
lead.at 0 0.42 -0.1 0
lead.yaw 0 72
lead.play 0 gather 1.7 0
lead.hip 0 0 0 2
lead.spine 0 -8 0 0 | 3.3 -8 0 0 | 4.8 4 0 0
lead.head 0 4 8 0
lead.holdr 0 0.6 0.4 0.655 1
lead.holdl 0 0.665 0.4 0.735 1
lead.palmr 0 0 90 -90 1
lead.palml 0 0 90 -90 1
lead.brow 0 0.8
lead.grip 0 0.35 0.35
gran.palmr 0 90 -90 0 1
gran.grip 0 0.55 0.3 | 2.6 0.55 0.3 | 3.4 0.05 0.1
wool.at 0 -0.02 1.08 0.61
stool.at 0 -1.05 0.75 0
candle.at 0 -1.05 0.75 0.44
flame.at 0 -1.05 0.75 0.565
wick.at 0 -1.05 0.7 0.66
wick.power 0 26 2700 3 300 | 4.15 26 2700 3 300 | 4.25 0 2700 3 300
wick.flicker 0 0.35
fill.at 0 -1.6 -1.6 1.7
fill.power 0 26 6200 60 620
gran.holdr 0 0.645 0.575 0.7 1 | 2.7 0.645 0.575 0.7 1 | 3.5 0.66 0.64 0.655 1 | 6 0.66 0.65 0.65 1
lead.neck 0 -14 14 0 | 3.2 -14 14 0 | 4.6 12 10 0 | 6 16 10 0
cam.eye 0 -0.42 0.88 0.99 | 6 -0.3 0.84 0.97
cam.aim 0 0.6 0.36 0.8 | 6 0.6 0.34 0.8
cam.lens 0 40
cam.focus 0 0 2.2
cam.hand 0 0.6 0.6
flame.show 0 1 | 4.2 0
)stage";
    static constexpr const char* chest=R"stage(stage hearth
length 6
actor lead hero plain
prop box chest
prop fold shawl
prop shawl shawl hung
prop urn urn
prop stool stool
lamp fill open
sun.at 0 -100 24
sun.power 0 16 4700 0.8 2.4
sky.power 0 0.35 0.12
air.fog 0 0.025 0 1.2
air.tint 0 5200 0.012
look.ev 0 2.5
dust.rate 0 30
set.wind 0 0.03 -0.02 0
dust.tint 0 0.9 0.75 0.5
box.at 0 -0.05 0.15 0
fold.at 0 -0.05 0.15 0.2
fold.show 0 1 | 2.2 0
shawl.show 0 0 | 2.2 1
shawl.on 0 lead hand_l
stool.at 0 0.62 0.95 0
urn.at 0 0.62 0.95 0.44
shawl.plumb 0 1
shawl.at 0 0 0 0
shawl.turn 0 0 30 0
lead.handr 0 40 10 58 1 | 2.2 44 8 56 1 | 2.7 54 9 82 1 | 3.4 48 9 112 1 | 6 36 8 124 1
lead.handl 0 38 -14 60 1 | 2.2 43 -9 56 1 | 2.7 54 -7 82 1 | 3.4 48 -7 112 1 | 6 36 -8 124 1
lead.palmr 0 -70 -20 0 0.8
lead.palml 0 -70 20 0 0.8
lead.grip 0 0.2 0.2 | 2 0.2 0.2 | 2.3 0.85 0.85
lead.at 0 -0.72 0.15 0
lead.play 0 chest 0.42 0.12 | 2.3 chest 0.8 0.26 0.5
lead.brow 0 0.6
lead.neck 0 4 0 0 | 3.6 14 0 0
cam.eye 0 0.95 -1.75 1.05 | 6 0.8 -1.55 1.1
cam.aim 0 -0.38 0.15 0.92 | 3.4 -0.42 0.15 1.24 | 6 -0.42 0.15 1.28
cam.lens 0 50
cam.focus 0 0 2.6
cam.hand 0 0.7 0.6
fill.at 0 0.8 -1.6 1.4
fill.power 0 84 5600 60 600
)stage";
    static constexpr const char* steps=R"stage(stage rim
length 8
actor lead hero cape
lamp fill open
prop urn urn
sun.at 0 48 47
sun.power 0 9 5000 1.3 1.2
sky.power 0 1.7 1.4
sky.storm 0 0.1
air.fog 0 0.016 700 1
air.tint 0 3900 0.26
look.ev 0 0.45
sun.disc 0 0.42 1
set.wind 0 3.4 -1.8 0.2
set.gust 0 1.1
dust.rate 0 18
set.crop 0 0
urn.on 0 lead spine_01
urn.at 0 30.5 0 -15
lead.clasp 0 1
lead.grip 0 0.3 0.28
lead.handl 0 23.475 -7.8 -18.5464 1
lead.palml 0 -11.6503 -53.1301 90 1
lead.handr 0 23.9456 13.5171 -3.52 1
lead.palmr 0 -59.8265 180 174.2597 1
set.centre 0 500 62 0
lead.at 0 506 62.2 0 | 3 507.2 62.2 0 | 8 507.2 62.2 0
lead.play 0 walk 0 0.8 | 3 idle 0 1 0.5
lead.neck 0 0 0 0 | 3.2 0 0 0 | 4.4 -30 0 0 | 8 -34 0 0
lead.spine 0 0 0 0 | 3.4 0 0 0 | 4.6 -8 0 0
cam.eye 0 500 60.8 0.95
cam.aim 0 512 62.4 0.7 | 8 512 62.4 1.7
cam.lens 0 62
cam.focus 0 -4 9
cam.hand 0 0.5 0.5
look.sat 0 0.78
fill.power 0 0 5600 60 600
)stage";
};
}
