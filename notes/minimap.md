# The game's minimaps and the radar

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

- THE GAME'S MINIMAPS (2026-11-30 01:00-02:45). HUD (Apt "AdventureHud") object 0x3b26a8: current map record
  at +0x70 + idx*0x48 (idx +0xb8), filled by 0x1e6640 from the area movie's Apt variables iAHUD.mh.l / t / r / b
  (world rectangle), w / h (picture size), n, a; 0x1e7500 maps the hero into it linearly. The pictures are per area
  Apt movies in the level pack ('apxf' titled <pack>_<area>, e.g. e02c03_24-27d, e01c04_mausoleum02): 'cons' (Apt
  constant file: entries {1, name offset}{7 int | 6 float}), 'ibur' geometry: colour groups {u32 2, RGBA alpha
  0x7f, 32 zero bytes} then polygons (int16 vertex count, sign varies, then (x, y) int16 vertices; fanned), first
  group the dark background, then the light walkable fill, dark fills over it (pillars, walls). Placement: shape
  units are 1/16 or 1/32 picture pixel: the first polygon's int16 tag after the background colour is -2 for 1/16
  (Rohan, Eregion, Pelennor) and +2 for 1/32 (East Moria, Helm's Deep, Osgiliath, Minas Tirith); some maps also go
  through a movie matrix in 'apti' (mausoleum02 0.3455 + (24.55, 11.4)). The picture spans l..r x t..b, no rotation.
  PROVEN in the port's code 2026-11-30 03:00 (build\build\tta_gen\tta_012.cpp):
  - 0x1e7500 puts the hero at w'*(x-l)/(r-l), h'*(z-t)/(b-t);
  - it sets iAHUD.m.iMap._width / _height = w', h', iMap._x / _y, iAHUD.m._rotation (180 - camera yaw) and
    iAHUD.p._x / _y / _rotation;
  - w', h' are the record's w, h times the HUD zoom at 0x36de7c (0x1e6bc8: the zoom is smoothed toward 100 %,
    the shorter side at least 100, at most 1500);
  - record fields: +0x24 r, +0x28 l, +0x2c b, +0x30 t, +0x34 w, +0x38 h, +0x3c n, +0x40 a.
  Where the Apt shape's declared bounds (apti: u32 1, 0x09876543, left, top, right, bottom) differ from w, h, the
  bounds can be the size instead (hall2: 100 %).
  tools\minimask.py tries three placements per map: 16 w h (+ matrix), unit w h, unit bounds. It keeps the best
  one when a trail fits it 60 %+. Trails come from the dev PCSX2 bot's walked maps and from the port test copy's
  game_test\access\maps\*.walked.json (Helm's Deep, Osgiliath, Minas Tirith, Pelennor were walked there); the best
  fit over the sources counts, because the port's Eregion trail has teleport hops off the road.
  Result 03:02: 23 of 45 maps kept (5 before):
  - Eregion zone8-9 97 %, zone12-27 91 %;
  - East Moria hall1 93 %, hall2 100 %, hall2start 80 %, hall2middle 84 %, mausoleum01 89 %, khazaddum 89 %;
  - Rohan 20-23d 100 %, 24-27d 97 %, 48-51d 94 %, 70-75d 99 %, 80-84d 94 %;
  - Helm's Deep mainkeep 99 %; Osgiliath plaza 71 %;
  - Minas Tirith alleywaysandouterwall 96 %, berethorhome 74 %, fourthgate 99 %, secondgate 100 %, thirdgate 97 %;
  - Pelennor 1-5 94 %, 6-10 65 %, 11-15 100 %.
  Tools: tools\minimaps.py (parse, draw), tools\minicheck.py, tools\minibbox.py (model test per map),
  tools\minimask.py (-> mod\maps\<level>.mini, 0.5 m walkable cells grown 1 m). tools\linkwatch.sh reruns it every
  3 minutes and copies the .mini files to both emulator copies. The mod loads <level>.mini ("COLL n minimaps"), and
  a cell dark on the minimaps costs 3x in collPlan. 45 area minimaps exist in 8 of 9 levels (none in E02C01).
  Copied to pcsx2\access and the dev copy 03:02.
- Minimap (capture research\port\caps\frame_014925.png and TTA_2D_TRACE=2): a round map at the top right, green disc
  (Apt fill 0x31492b), the walkable road drawn as a pale strip (rgba 0x8fbc71, triangle strips of 30 and 22 vertices
  from the Apt shape renderer 0x2ca3ec / 0x2ca698), the yellow hero arrow, a red marker and the "N" letter. The road
  is a vector shape the HUD movie draws from the level's data, so the designers' own map of walkable roads exists for
  every region. HYPOTHESIS: its shape data and the world-to-map matrix can be read at the Apt shape call 0x2c9a08.
- Minimaps that do not fit yet (22 of 45):
  - West Moria mapmoria2-4 (best 50 %);
  - Eregion outpost, zone3, zone11, zone19-22;
  - East Moria catwalks, mausoleum02 (59 %);
  - Rohan's two-floor cave 55-58 (shapes down to y -24166: a nested sprite placement not read);
  - Helm's Deep hallwayarmory, nightkeep;
  - Osgiliath alleyways, beachhead, rooftop, sewers;
  - Minas Tirith throneroom, witchking; Pelennor 16-21, 21-26 (no trail inside yet).
  tools\minifit.py (free scale and offset search) overfits: do not use it. Next route: the port's 2D trace
  (TTA_2D_TRACE=2 prints each drawn strip's first and last screen point; the light road is rgba 8e946c in Moria,
  8fbc71 in Eregion) plus the hero position from --dump-ram gives the true shape-to-screen placement. The port test
  copy runs hidden from any state in research\port\states (one run from emoria_start: 120 frames, 1 s).
- How the radar draws the walkable area: PARTLY SETTLED on the port (2026-11-28, see the Minimap fact): the road is
  an Apt vector shape. Open: where its full shape data sits, the world-to-map matrix, and whether the shape covers the
  whole region or only pieces near the hero. Settling test: a native hook on 0x2c9a08 / 0x218fb8 logging the road's
  vertices and the clip matrix while a pad script walks; fit them to the hero's world position.
