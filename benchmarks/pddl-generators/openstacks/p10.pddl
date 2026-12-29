(define (problem os)
(:domain openstacks-sequencedstrips-nonADL)
(:objects
n0 n1 n2 n3 n4 n5 n6 n7 n8 n9 n10 n11 n12 n13 n14 n15 n16 n17 n18 n19 n20 n21 n22 n23 n24 n25 n26 n27 n28 n29 n30 n31 n32 n33 n34 n35 n36 n37 n38 n39 n40 n41 n42 n43 n44 n45 n46 n47 n48 n49 n50 n51 n52 n53 n54 n55 n56 n57 n58 n59 n60 n61 n62 n63 n64 n65 n66 n67 n68 n69 n70 n71 n72 n73 n74 n75 n76 n77 n78 n79 n80 n81 n82 n83 n84 n85 n86 n87 n88 n89 n90 n91 n92 n93 n94 n95 n96 n97 n98 n99 n100 n101 n102 n103 n104 n105 n106 n107 n108 n109 n110 n111 n112 n113 n114 n115 n116 n117 n118 n119 n120 n121 n122 n123 n124 n125 n126 n127 n128 n129 n130 n131 n132 n133 n134 n135 n136 n137 n138 n139 n140 n141 n142 n143 n144 n145 n146 n147 n148 n149 n150 n151 n152 n153 n154 n155 n156 n157 n158 n159 n160 n161 n162 n163 n164 n165 n166 n167 n168 n169 n170 n171 n172 n173 n174 n175 n176 n177 n178 n179 n180 n181 n182 n183 n184 n185 n186 n187 n188 n189 n190 n191 n192 n193 n194 n195 n196 n197 n198 n199 n200 n201 n202 n203 n204 n205 n206 n207 n208 n209 n210 n211 n212 n213 n214 n215 n216 n217 n218 n219 n220 n221 n222 n223 n224 n225 n226 n227 n228 n229 n230 n231 n232 n233 n234 n235 n236 n237 n238 n239 n240 n241 n242 n243 n244 n245 n246 n247 n248 n249 n250 n251 n252 n253 n254 n255 n256 n257 n258 n259 n260 n261 n262 n263 n264 n265 n266 n267 n268 n269 n270 n271 n272 n273 n274 n275 n276 n277 n278 n279 n280 n281 n282 n283 n284 n285 n286 n287 n288 n289 n290 n291 n292 n293 n294 n295 n296 n297 n298 n299 n300 n301 n302 n303 n304 n305 n306 n307 n308 n309 n310 n311 n312 n313 n314 n315 n316 n317 n318 n319 n320 n321 n322 n323 n324 n325 n326 n327 n328 n329 n330  - count
)

(:init
(next-count n0 n1) (next-count n1 n2) (next-count n2 n3) (next-count n3 n4) (next-count n4 n5) (next-count n5 n6) (next-count n6 n7) (next-count n7 n8) (next-count n8 n9) (next-count n9 n10) (next-count n10 n11) (next-count n11 n12) (next-count n12 n13) (next-count n13 n14) (next-count n14 n15) (next-count n15 n16) (next-count n16 n17) (next-count n17 n18) (next-count n18 n19) (next-count n19 n20) (next-count n20 n21) (next-count n21 n22) (next-count n22 n23) (next-count n23 n24) (next-count n24 n25) (next-count n25 n26) (next-count n26 n27) (next-count n27 n28) (next-count n28 n29) (next-count n29 n30) (next-count n30 n31) (next-count n31 n32) (next-count n32 n33) (next-count n33 n34) (next-count n34 n35) (next-count n35 n36) (next-count n36 n37) (next-count n37 n38) (next-count n38 n39) (next-count n39 n40) (next-count n40 n41) (next-count n41 n42) (next-count n42 n43) (next-count n43 n44) (next-count n44 n45) (next-count n45 n46) (next-count n46 n47) (next-count n47 n48) (next-count n48 n49) (next-count n49 n50) (next-count n50 n51) (next-count n51 n52) (next-count n52 n53) (next-count n53 n54) (next-count n54 n55) (next-count n55 n56) (next-count n56 n57) (next-count n57 n58) (next-count n58 n59) (next-count n59 n60) (next-count n60 n61) (next-count n61 n62) (next-count n62 n63) (next-count n63 n64) (next-count n64 n65) (next-count n65 n66) (next-count n66 n67) (next-count n67 n68) (next-count n68 n69) (next-count n69 n70) (next-count n70 n71) (next-count n71 n72) (next-count n72 n73) (next-count n73 n74) (next-count n74 n75) (next-count n75 n76) (next-count n76 n77) (next-count n77 n78) (next-count n78 n79) (next-count n79 n80) (next-count n80 n81) (next-count n81 n82) (next-count n82 n83) (next-count n83 n84) (next-count n84 n85) (next-count n85 n86) (next-count n86 n87) (next-count n87 n88) (next-count n88 n89) (next-count n89 n90) (next-count n90 n91) (next-count n91 n92) (next-count n92 n93) (next-count n93 n94) (next-count n94 n95) (next-count n95 n96) (next-count n96 n97) (next-count n97 n98) (next-count n98 n99) (next-count n99 n100) (next-count n100 n101) (next-count n101 n102) (next-count n102 n103) (next-count n103 n104) (next-count n104 n105) (next-count n105 n106) (next-count n106 n107) (next-count n107 n108) (next-count n108 n109) (next-count n109 n110) (next-count n110 n111) (next-count n111 n112) (next-count n112 n113) (next-count n113 n114) (next-count n114 n115) (next-count n115 n116) (next-count n116 n117) (next-count n117 n118) (next-count n118 n119) (next-count n119 n120) (next-count n120 n121) (next-count n121 n122) (next-count n122 n123) (next-count n123 n124) (next-count n124 n125) (next-count n125 n126) (next-count n126 n127) (next-count n127 n128) (next-count n128 n129) (next-count n129 n130) (next-count n130 n131) (next-count n131 n132) (next-count n132 n133) (next-count n133 n134) (next-count n134 n135) (next-count n135 n136) (next-count n136 n137) (next-count n137 n138) (next-count n138 n139) (next-count n139 n140) (next-count n140 n141) (next-count n141 n142) (next-count n142 n143) (next-count n143 n144) (next-count n144 n145) (next-count n145 n146) (next-count n146 n147) (next-count n147 n148) (next-count n148 n149) (next-count n149 n150) (next-count n150 n151) (next-count n151 n152) (next-count n152 n153) (next-count n153 n154) (next-count n154 n155) (next-count n155 n156) (next-count n156 n157) (next-count n157 n158) (next-count n158 n159) (next-count n159 n160) (next-count n160 n161) (next-count n161 n162) (next-count n162 n163) (next-count n163 n164) (next-count n164 n165) (next-count n165 n166) (next-count n166 n167) (next-count n167 n168) (next-count n168 n169) (next-count n169 n170) (next-count n170 n171) (next-count n171 n172) (next-count n172 n173) (next-count n173 n174) (next-count n174 n175) (next-count n175 n176) (next-count n176 n177) (next-count n177 n178) (next-count n178 n179) (next-count n179 n180) (next-count n180 n181) (next-count n181 n182) (next-count n182 n183) (next-count n183 n184) (next-count n184 n185) (next-count n185 n186) (next-count n186 n187) (next-count n187 n188) (next-count n188 n189) (next-count n189 n190) (next-count n190 n191) (next-count n191 n192) (next-count n192 n193) (next-count n193 n194) (next-count n194 n195) (next-count n195 n196) (next-count n196 n197) (next-count n197 n198) (next-count n198 n199) (next-count n199 n200) (next-count n200 n201) (next-count n201 n202) (next-count n202 n203) (next-count n203 n204) (next-count n204 n205) (next-count n205 n206) (next-count n206 n207) (next-count n207 n208) (next-count n208 n209) (next-count n209 n210) (next-count n210 n211) (next-count n211 n212) (next-count n212 n213) (next-count n213 n214) (next-count n214 n215) (next-count n215 n216) (next-count n216 n217) (next-count n217 n218) (next-count n218 n219) (next-count n219 n220) (next-count n220 n221) (next-count n221 n222) (next-count n222 n223) (next-count n223 n224) (next-count n224 n225) (next-count n225 n226) (next-count n226 n227) (next-count n227 n228) (next-count n228 n229) (next-count n229 n230) (next-count n230 n231) (next-count n231 n232) (next-count n232 n233) (next-count n233 n234) (next-count n234 n235) (next-count n235 n236) (next-count n236 n237) (next-count n237 n238) (next-count n238 n239) (next-count n239 n240) (next-count n240 n241) (next-count n241 n242) (next-count n242 n243) (next-count n243 n244) (next-count n244 n245) (next-count n245 n246) (next-count n246 n247) (next-count n247 n248) (next-count n248 n249) (next-count n249 n250) (next-count n250 n251) (next-count n251 n252) (next-count n252 n253) (next-count n253 n254) (next-count n254 n255) (next-count n255 n256) (next-count n256 n257) (next-count n257 n258) (next-count n258 n259) (next-count n259 n260) (next-count n260 n261) (next-count n261 n262) (next-count n262 n263) (next-count n263 n264) (next-count n264 n265) (next-count n265 n266) (next-count n266 n267) (next-count n267 n268) (next-count n268 n269) (next-count n269 n270) (next-count n270 n271) (next-count n271 n272) (next-count n272 n273) (next-count n273 n274) (next-count n274 n275) (next-count n275 n276) (next-count n276 n277) (next-count n277 n278) (next-count n278 n279) (next-count n279 n280) (next-count n280 n281) (next-count n281 n282) (next-count n282 n283) (next-count n283 n284) (next-count n284 n285) (next-count n285 n286) (next-count n286 n287) (next-count n287 n288) (next-count n288 n289) (next-count n289 n290) (next-count n290 n291) (next-count n291 n292) (next-count n292 n293) (next-count n293 n294) (next-count n294 n295) (next-count n295 n296) (next-count n296 n297) (next-count n297 n298) (next-count n298 n299) (next-count n299 n300) (next-count n300 n301) (next-count n301 n302) (next-count n302 n303) (next-count n303 n304) (next-count n304 n305) (next-count n305 n306) (next-count n306 n307) (next-count n307 n308) (next-count n308 n309) (next-count n309 n310) (next-count n310 n311) (next-count n311 n312) (next-count n312 n313) (next-count n313 n314) (next-count n314 n315) (next-count n315 n316) (next-count n316 n317) (next-count n317 n318) (next-count n318 n319) (next-count n319 n320) (next-count n320 n321) (next-count n321 n322) (next-count n322 n323) (next-count n323 n324) (next-count n324 n325) (next-count n325 n326) (next-count n326 n327) (next-count n327 n328) (next-count n328 n329) (next-count n329 n330) 
(stacks-avail n0)

(waiting o1)
(includes o1 p2)(includes o1 p6)(includes o1 p13)(includes o1 p21)(includes o1 p46)(includes o1 p119)(includes o1 p164)(includes o1 p255)

(waiting o2)
(includes o2 p12)(includes o2 p28)(includes o2 p42)(includes o2 p207)(includes o2 p269)

(waiting o3)
(includes o3 p28)(includes o3 p30)(includes o3 p31)(includes o3 p86)(includes o3 p106)(includes o3 p131)(includes o3 p269)

(waiting o4)
(includes o4 p12)(includes o4 p60)(includes o4 p69)(includes o4 p137)(includes o4 p206)(includes o4 p234)(includes o4 p330)

(waiting o5)
(includes o5 p10)(includes o5 p40)(includes o5 p66)(includes o5 p69)(includes o5 p102)(includes o5 p133)

(waiting o6)
(includes o6 p6)(includes o6 p10)(includes o6 p107)(includes o6 p109)(includes o6 p189)

(waiting o7)
(includes o7 p1)(includes o7 p12)(includes o7 p15)(includes o7 p20)(includes o7 p31)(includes o7 p51)(includes o7 p96)(includes o7 p313)

(waiting o8)
(includes o8 p45)

(waiting o9)
(includes o9 p37)(includes o9 p63)(includes o9 p77)(includes o9 p118)(includes o9 p131)(includes o9 p298)

(waiting o10)
(includes o10 p2)(includes o10 p15)(includes o10 p58)(includes o10 p73)(includes o10 p84)(includes o10 p89)(includes o10 p174)(includes o10 p282)(includes o10 p326)

(waiting o11)
(includes o11 p7)(includes o11 p15)(includes o11 p16)(includes o11 p28)(includes o11 p32)(includes o11 p65)(includes o11 p86)(includes o11 p109)(includes o11 p139)

(waiting o12)
(includes o12 p14)(includes o12 p17)(includes o12 p33)(includes o12 p36)(includes o12 p58)(includes o12 p59)(includes o12 p71)

(waiting o13)
(includes o13 p34)(includes o13 p60)(includes o13 p75)(includes o13 p149)

(waiting o14)
(includes o14 p11)(includes o14 p13)(includes o14 p18)(includes o14 p41)(includes o14 p47)(includes o14 p112)(includes o14 p138)(includes o14 p281)

(waiting o15)
(includes o15 p12)(includes o15 p28)(includes o15 p40)(includes o15 p57)(includes o15 p69)(includes o15 p186)(includes o15 p258)(includes o15 p285)

(waiting o16)
(includes o16 p7)(includes o16 p291)

(waiting o17)
(includes o17 p2)(includes o17 p5)(includes o17 p23)(includes o17 p26)(includes o17 p52)(includes o17 p58)(includes o17 p66)(includes o17 p83)(includes o17 p91)(includes o17 p100)(includes o17 p107)(includes o17 p123)(includes o17 p237)(includes o17 p329)

(waiting o18)
(includes o18 p2)(includes o18 p5)(includes o18 p54)(includes o18 p60)(includes o18 p263)

(waiting o19)
(includes o19 p7)(includes o19 p14)(includes o19 p39)(includes o19 p63)(includes o19 p120)(includes o19 p324)

(waiting o20)
(includes o20 p21)(includes o20 p23)(includes o20 p37)(includes o20 p39)(includes o20 p77)(includes o20 p98)(includes o20 p110)(includes o20 p133)(includes o20 p179)(includes o20 p215)(includes o20 p243)

(waiting o21)
(includes o21 p44)(includes o21 p62)(includes o21 p87)

(waiting o22)
(includes o22 p44)(includes o22 p69)(includes o22 p78)(includes o22 p229)(includes o22 p255)(includes o22 p303)(includes o22 p314)

(waiting o23)
(includes o23 p69)(includes o23 p94)(includes o23 p115)(includes o23 p203)(includes o23 p289)(includes o23 p300)

(waiting o24)
(includes o24 p67)(includes o24 p88)(includes o24 p112)(includes o24 p164)(includes o24 p278)(includes o24 p294)(includes o24 p320)

(waiting o25)
(includes o25 p8)(includes o25 p13)(includes o25 p21)(includes o25 p27)(includes o25 p35)(includes o25 p37)(includes o25 p54)(includes o25 p81)(includes o25 p82)

(waiting o26)
(includes o26 p15)(includes o26 p16)(includes o26 p20)(includes o26 p31)(includes o26 p33)(includes o26 p36)(includes o26 p37)(includes o26 p48)

(waiting o27)
(includes o27 p12)(includes o27 p35)(includes o27 p60)(includes o27 p63)(includes o27 p76)(includes o27 p83)(includes o27 p89)(includes o27 p228)(includes o27 p253)(includes o27 p329)

(waiting o28)
(includes o28 p2)(includes o28 p5)(includes o28 p6)(includes o28 p7)(includes o28 p16)(includes o28 p21)(includes o28 p28)(includes o28 p67)(includes o28 p71)(includes o28 p72)

(waiting o29)
(includes o29 p11)(includes o29 p23)(includes o29 p39)(includes o29 p84)(includes o29 p127)(includes o29 p165)(includes o29 p225)(includes o29 p236)

(waiting o30)
(includes o30 p43)(includes o30 p51)(includes o30 p58)(includes o30 p63)(includes o30 p102)(includes o30 p112)(includes o30 p116)(includes o30 p122)(includes o30 p139)(includes o30 p300)

(waiting o31)
(includes o31 p3)(includes o31 p9)(includes o31 p31)(includes o31 p50)(includes o31 p56)(includes o31 p94)(includes o31 p105)

(waiting o32)
(includes o32 p87)(includes o32 p97)(includes o32 p105)(includes o32 p147)

(waiting o33)
(includes o33 p15)(includes o33 p26)(includes o33 p47)(includes o33 p58)(includes o33 p150)(includes o33 p300)(includes o33 p304)

(waiting o34)
(includes o34 p16)(includes o34 p17)(includes o34 p46)(includes o34 p49)(includes o34 p58)(includes o34 p77)(includes o34 p97)(includes o34 p98)(includes o34 p141)(includes o34 p252)(includes o34 p253)(includes o34 p254)(includes o34 p306)

(waiting o35)
(includes o35 p20)(includes o35 p35)(includes o35 p40)(includes o35 p45)(includes o35 p85)(includes o35 p108)(includes o35 p203)(includes o35 p224)

(waiting o36)
(includes o36 p21)(includes o36 p27)(includes o36 p81)(includes o36 p161)

(waiting o37)
(includes o37 p5)(includes o37 p25)(includes o37 p40)

(waiting o38)
(includes o38 p78)(includes o38 p84)(includes o38 p116)(includes o38 p259)

(waiting o39)
(includes o39 p20)(includes o39 p30)(includes o39 p56)(includes o39 p64)(includes o39 p66)(includes o39 p72)(includes o39 p83)(includes o39 p104)(includes o39 p108)(includes o39 p159)(includes o39 p228)

(waiting o40)
(includes o40 p12)(includes o40 p17)(includes o40 p23)(includes o40 p30)(includes o40 p60)(includes o40 p64)(includes o40 p67)(includes o40 p91)(includes o40 p95)(includes o40 p179)

(waiting o41)
(includes o41 p19)(includes o41 p41)(includes o41 p79)(includes o41 p87)(includes o41 p91)(includes o41 p184)

(waiting o42)
(includes o42 p25)(includes o42 p27)(includes o42 p29)(includes o42 p30)(includes o42 p73)(includes o42 p96)(includes o42 p97)(includes o42 p145)(includes o42 p298)

(waiting o43)
(includes o43 p14)(includes o43 p25)(includes o43 p48)(includes o43 p65)(includes o43 p75)(includes o43 p82)(includes o43 p89)(includes o43 p112)

(waiting o44)
(includes o44 p17)(includes o44 p39)(includes o44 p53)(includes o44 p58)(includes o44 p101)(includes o44 p109)(includes o44 p196)(includes o44 p249)(includes o44 p262)

(waiting o45)
(includes o45 p21)(includes o45 p68)(includes o45 p120)(includes o45 p170)(includes o45 p292)(includes o45 p311)

(waiting o46)
(includes o46 p5)(includes o46 p34)(includes o46 p93)(includes o46 p136)(includes o46 p163)

(waiting o47)
(includes o47 p90)(includes o47 p111)(includes o47 p163)(includes o47 p181)(includes o47 p215)

(waiting o48)
(includes o48 p9)(includes o48 p31)(includes o48 p35)(includes o48 p55)(includes o48 p56)(includes o48 p57)(includes o48 p87)(includes o48 p218)

(waiting o49)
(includes o49 p28)(includes o49 p30)(includes o49 p46)(includes o49 p49)(includes o49 p65)(includes o49 p71)(includes o49 p72)(includes o49 p75)(includes o49 p87)(includes o49 p114)(includes o49 p136)(includes o49 p229)

(waiting o50)
(includes o50 p4)(includes o50 p36)(includes o50 p49)(includes o50 p52)(includes o50 p60)(includes o50 p66)(includes o50 p80)(includes o50 p83)(includes o50 p98)(includes o50 p117)(includes o50 p128)(includes o50 p138)

(waiting o51)
(includes o51 p38)(includes o51 p112)(includes o51 p201)(includes o51 p326)

(waiting o52)
(includes o52 p65)(includes o52 p75)(includes o52 p81)(includes o52 p96)(includes o52 p100)(includes o52 p124)(includes o52 p142)

(waiting o53)
(includes o53 p18)(includes o53 p40)(includes o53 p71)(includes o53 p72)(includes o53 p87)(includes o53 p98)(includes o53 p141)(includes o53 p245)(includes o53 p269)(includes o53 p317)

(waiting o54)
(includes o54 p18)(includes o54 p58)(includes o54 p72)(includes o54 p88)(includes o54 p90)(includes o54 p128)(includes o54 p152)(includes o54 p185)(includes o54 p200)

(waiting o55)
(includes o55 p29)(includes o55 p34)(includes o55 p40)(includes o55 p41)(includes o55 p44)(includes o55 p72)(includes o55 p73)(includes o55 p78)(includes o55 p82)(includes o55 p215)(includes o55 p312)

(waiting o56)
(includes o56 p16)(includes o56 p23)(includes o56 p31)(includes o56 p46)(includes o56 p53)(includes o56 p65)(includes o56 p66)(includes o56 p72)(includes o56 p86)(includes o56 p161)(includes o56 p248)

(waiting o57)
(includes o57 p14)(includes o57 p19)(includes o57 p35)(includes o57 p40)(includes o57 p53)(includes o57 p60)(includes o57 p136)(includes o57 p286)

(waiting o58)
(includes o58 p20)(includes o58 p44)(includes o58 p52)(includes o58 p58)(includes o58 p73)(includes o58 p272)

(waiting o59)
(includes o59 p5)(includes o59 p13)(includes o59 p55)(includes o59 p77)(includes o59 p90)(includes o59 p109)(includes o59 p113)(includes o59 p115)(includes o59 p133)(includes o59 p140)(includes o59 p153)(includes o59 p243)

(waiting o60)
(includes o60 p44)(includes o60 p78)(includes o60 p87)(includes o60 p112)(includes o60 p221)(includes o60 p284)

(waiting o61)
(includes o61 p30)(includes o61 p53)(includes o61 p74)(includes o61 p212)

(waiting o62)
(includes o62 p12)(includes o62 p20)(includes o62 p31)(includes o62 p42)(includes o62 p57)(includes o62 p72)(includes o62 p79)(includes o62 p84)(includes o62 p88)(includes o62 p92)(includes o62 p130)(includes o62 p300)

(waiting o63)
(includes o63 p4)(includes o63 p48)(includes o63 p70)(includes o63 p75)(includes o63 p87)(includes o63 p127)(includes o63 p147)(includes o63 p269)

(waiting o64)
(includes o64 p46)(includes o64 p70)(includes o64 p89)(includes o64 p263)(includes o64 p313)

(waiting o65)
(includes o65 p15)(includes o65 p17)(includes o65 p83)(includes o65 p84)(includes o65 p92)(includes o65 p95)(includes o65 p137)(includes o65 p140)(includes o65 p157)(includes o65 p174)(includes o65 p212)(includes o65 p220)(includes o65 p273)

(waiting o66)
(includes o66 p8)(includes o66 p12)(includes o66 p27)(includes o66 p69)(includes o66 p89)(includes o66 p115)(includes o66 p118)(includes o66 p226)(includes o66 p320)

(waiting o67)
(includes o67 p4)(includes o67 p12)(includes o67 p52)(includes o67 p61)(includes o67 p62)(includes o67 p65)(includes o67 p124)(includes o67 p224)(includes o67 p225)(includes o67 p244)

(waiting o68)
(includes o68 p14)(includes o68 p23)(includes o68 p28)(includes o68 p52)(includes o68 p72)(includes o68 p85)(includes o68 p95)(includes o68 p96)(includes o68 p117)(includes o68 p123)(includes o68 p266)(includes o68 p283)

(waiting o69)
(includes o69 p20)(includes o69 p23)(includes o69 p41)(includes o69 p52)(includes o69 p66)(includes o69 p108)(includes o69 p114)(includes o69 p118)(includes o69 p265)(includes o69 p266)(includes o69 p290)

(waiting o70)
(includes o70 p36)(includes o70 p46)(includes o70 p48)(includes o70 p65)(includes o70 p77)(includes o70 p83)(includes o70 p88)(includes o70 p93)(includes o70 p115)(includes o70 p139)(includes o70 p195)(includes o70 p255)(includes o70 p309)

(waiting o71)
(includes o71 p23)(includes o71 p52)(includes o71 p55)(includes o71 p74)(includes o71 p84)(includes o71 p166)

(waiting o72)
(includes o72 p41)(includes o72 p42)(includes o72 p61)(includes o72 p86)(includes o72 p110)(includes o72 p114)(includes o72 p151)(includes o72 p163)

(waiting o73)
(includes o73 p31)(includes o73 p45)(includes o73 p52)(includes o73 p71)(includes o73 p85)(includes o73 p111)(includes o73 p127)(includes o73 p128)(includes o73 p187)(includes o73 p214)(includes o73 p229)

(waiting o74)
(includes o74 p13)(includes o74 p21)(includes o74 p24)(includes o74 p26)(includes o74 p81)(includes o74 p91)(includes o74 p93)(includes o74 p96)(includes o74 p125)(includes o74 p136)(includes o74 p159)(includes o74 p178)(includes o74 p254)

(waiting o75)
(includes o75 p11)(includes o75 p18)(includes o75 p54)(includes o75 p59)(includes o75 p65)(includes o75 p74)(includes o75 p76)(includes o75 p80)(includes o75 p97)(includes o75 p141)(includes o75 p174)(includes o75 p276)(includes o75 p295)

(waiting o76)
(includes o76 p23)(includes o76 p30)(includes o76 p36)(includes o76 p72)(includes o76 p73)(includes o76 p77)(includes o76 p82)(includes o76 p93)(includes o76 p95)(includes o76 p97)(includes o76 p173)(includes o76 p235)

(waiting o77)
(includes o77 p25)(includes o77 p66)(includes o77 p71)(includes o77 p81)(includes o77 p104)(includes o77 p108)(includes o77 p127)(includes o77 p135)(includes o77 p167)(includes o77 p175)

(waiting o78)
(includes o78 p35)(includes o78 p120)(includes o78 p133)(includes o78 p243)(includes o78 p246)

(waiting o79)
(includes o79 p29)(includes o79 p62)(includes o79 p79)(includes o79 p121)(includes o79 p170)(includes o79 p171)(includes o79 p257)

(waiting o80)
(includes o80 p13)(includes o80 p46)(includes o80 p50)(includes o80 p78)(includes o80 p109)(includes o80 p110)(includes o80 p121)(includes o80 p140)(includes o80 p156)(includes o80 p163)(includes o80 p216)

(waiting o81)
(includes o81 p13)(includes o81 p16)(includes o81 p59)(includes o81 p74)(includes o81 p75)(includes o81 p82)(includes o81 p97)(includes o81 p102)(includes o81 p119)(includes o81 p134)(includes o81 p236)

(waiting o82)
(includes o82 p2)(includes o82 p26)(includes o82 p53)(includes o82 p55)(includes o82 p61)(includes o82 p84)(includes o82 p89)(includes o82 p133)(includes o82 p140)(includes o82 p173)(includes o82 p211)(includes o82 p308)

(waiting o83)
(includes o83 p59)(includes o83 p67)(includes o83 p102)(includes o83 p138)

(waiting o84)
(includes o84 p6)(includes o84 p77)(includes o84 p82)(includes o84 p102)(includes o84 p119)(includes o84 p155)(includes o84 p156)(includes o84 p160)(includes o84 p195)

(waiting o85)
(includes o85 p10)(includes o85 p12)(includes o85 p71)(includes o85 p72)(includes o85 p99)(includes o85 p126)(includes o85 p145)(includes o85 p156)(includes o85 p172)(includes o85 p210)(includes o85 p244)

(waiting o86)
(includes o86 p20)(includes o86 p65)(includes o86 p83)(includes o86 p100)(includes o86 p102)(includes o86 p109)(includes o86 p125)(includes o86 p126)(includes o86 p130)(includes o86 p138)(includes o86 p159)(includes o86 p161)(includes o86 p178)

(waiting o87)
(includes o87 p30)(includes o87 p31)(includes o87 p53)(includes o87 p70)(includes o87 p84)(includes o87 p125)(includes o87 p144)(includes o87 p151)(includes o87 p317)

(waiting o88)
(includes o88 p30)(includes o88 p46)(includes o88 p68)(includes o88 p106)(includes o88 p161)(includes o88 p235)(includes o88 p308)(includes o88 p326)

(waiting o89)
(includes o89 p3)(includes o89 p33)(includes o89 p38)(includes o89 p72)(includes o89 p115)(includes o89 p121)(includes o89 p122)(includes o89 p152)(includes o89 p202)

(waiting o90)
(includes o90 p9)(includes o90 p14)(includes o90 p34)(includes o90 p71)(includes o90 p76)(includes o90 p105)(includes o90 p121)(includes o90 p130)(includes o90 p200)

(waiting o91)
(includes o91 p25)(includes o91 p66)(includes o91 p76)(includes o91 p99)(includes o91 p105)(includes o91 p107)(includes o91 p111)(includes o91 p120)(includes o91 p125)(includes o91 p127)(includes o91 p141)(includes o91 p240)(includes o91 p246)(includes o91 p308)

(waiting o92)
(includes o92 p25)(includes o92 p35)(includes o92 p60)(includes o92 p76)(includes o92 p103)(includes o92 p106)(includes o92 p121)(includes o92 p149)(includes o92 p190)(includes o92 p196)(includes o92 p204)(includes o92 p315)

(waiting o93)
(includes o93 p2)(includes o93 p11)(includes o93 p17)(includes o93 p28)(includes o93 p31)(includes o93 p44)(includes o93 p62)(includes o93 p74)(includes o93 p87)(includes o93 p97)(includes o93 p106)(includes o93 p119)(includes o93 p141)(includes o93 p330)

(waiting o94)
(includes o94 p15)(includes o94 p28)(includes o94 p36)(includes o94 p44)(includes o94 p47)(includes o94 p50)(includes o94 p89)(includes o94 p118)(includes o94 p137)

(waiting o95)
(includes o95 p31)(includes o95 p33)(includes o95 p70)(includes o95 p92)(includes o95 p109)(includes o95 p117)(includes o95 p118)(includes o95 p139)(includes o95 p285)

(waiting o96)
(includes o96 p23)(includes o96 p37)(includes o96 p53)(includes o96 p72)(includes o96 p102)(includes o96 p119)(includes o96 p141)(includes o96 p154)(includes o96 p173)

(waiting o97)
(includes o97 p18)(includes o97 p41)(includes o97 p64)(includes o97 p78)(includes o97 p101)(includes o97 p125)

(waiting o98)
(includes o98 p77)(includes o98 p84)(includes o98 p121)(includes o98 p201)(includes o98 p304)(includes o98 p327)

(waiting o99)
(includes o99 p18)(includes o99 p41)(includes o99 p85)(includes o99 p93)(includes o99 p100)(includes o99 p105)(includes o99 p109)(includes o99 p111)(includes o99 p116)(includes o99 p128)(includes o99 p135)(includes o99 p138)(includes o99 p153)(includes o99 p158)(includes o99 p204)

(waiting o100)
(includes o100 p8)(includes o100 p59)(includes o100 p109)(includes o100 p148)(includes o100 p160)(includes o100 p263)

(waiting o101)
(includes o101 p40)(includes o101 p77)(includes o101 p90)(includes o101 p107)(includes o101 p116)(includes o101 p151)(includes o101 p156)(includes o101 p252)(includes o101 p270)

(waiting o102)
(includes o102 p19)(includes o102 p49)(includes o102 p74)(includes o102 p108)(includes o102 p111)(includes o102 p117)(includes o102 p122)(includes o102 p166)(includes o102 p191)(includes o102 p196)(includes o102 p216)(includes o102 p247)

(waiting o103)
(includes o103 p51)(includes o103 p53)(includes o103 p84)(includes o103 p117)

(waiting o104)
(includes o104 p56)(includes o104 p72)(includes o104 p85)(includes o104 p132)(includes o104 p234)

(waiting o105)
(includes o105 p73)(includes o105 p85)(includes o105 p88)(includes o105 p122)(includes o105 p123)(includes o105 p177)(includes o105 p179)

(waiting o106)
(includes o106 p12)(includes o106 p14)(includes o106 p18)(includes o106 p52)(includes o106 p65)(includes o106 p74)(includes o106 p90)(includes o106 p96)(includes o106 p107)(includes o106 p126)(includes o106 p129)(includes o106 p140)(includes o106 p172)

(waiting o107)
(includes o107 p4)(includes o107 p29)(includes o107 p94)(includes o107 p95)(includes o107 p173)(includes o107 p176)(includes o107 p232)(includes o107 p283)

(waiting o108)
(includes o108 p9)(includes o108 p17)(includes o108 p46)(includes o108 p64)(includes o108 p67)(includes o108 p74)(includes o108 p79)(includes o108 p92)(includes o108 p95)(includes o108 p109)(includes o108 p125)(includes o108 p134)(includes o108 p138)(includes o108 p151)(includes o108 p192)(includes o108 p210)(includes o108 p312)

(waiting o109)
(includes o109 p19)(includes o109 p23)(includes o109 p44)(includes o109 p49)(includes o109 p56)(includes o109 p75)(includes o109 p84)(includes o109 p92)(includes o109 p109)(includes o109 p186)(includes o109 p189)(includes o109 p199)(includes o109 p230)

(waiting o110)
(includes o110 p71)(includes o110 p103)(includes o110 p109)(includes o110 p124)(includes o110 p138)(includes o110 p155)(includes o110 p166)(includes o110 p176)(includes o110 p201)(includes o110 p203)(includes o110 p268)

(waiting o111)
(includes o111 p54)(includes o111 p60)(includes o111 p75)(includes o111 p121)(includes o111 p134)(includes o111 p137)(includes o111 p138)(includes o111 p143)(includes o111 p156)(includes o111 p160)(includes o111 p188)(includes o111 p313)

(waiting o112)
(includes o112 p26)(includes o112 p116)(includes o112 p117)(includes o112 p153)(includes o112 p164)(includes o112 p165)(includes o112 p183)(includes o112 p185)(includes o112 p287)

(waiting o113)
(includes o113 p12)(includes o113 p52)(includes o113 p86)(includes o113 p92)(includes o113 p116)(includes o113 p117)(includes o113 p120)(includes o113 p153)(includes o113 p170)(includes o113 p172)(includes o113 p190)(includes o113 p195)(includes o113 p265)(includes o113 p280)(includes o113 p294)(includes o113 p301)(includes o113 p325)

(waiting o114)
(includes o114 p78)(includes o114 p90)(includes o114 p97)(includes o114 p98)(includes o114 p148)(includes o114 p151)(includes o114 p177)(includes o114 p313)

(waiting o115)
(includes o115 p71)(includes o115 p76)(includes o115 p93)(includes o115 p107)(includes o115 p182)(includes o115 p203)(includes o115 p330)

(waiting o116)
(includes o116 p15)(includes o116 p21)(includes o116 p28)(includes o116 p39)(includes o116 p42)(includes o116 p85)(includes o116 p94)(includes o116 p108)(includes o116 p114)(includes o116 p159)(includes o116 p174)(includes o116 p183)(includes o116 p187)(includes o116 p189)

(waiting o117)
(includes o117 p19)(includes o117 p68)(includes o117 p88)(includes o117 p96)(includes o117 p101)(includes o117 p123)(includes o117 p185)(includes o117 p211)(includes o117 p217)(includes o117 p322)

(waiting o118)
(includes o118 p45)(includes o118 p89)(includes o118 p106)(includes o118 p109)(includes o118 p128)(includes o118 p133)(includes o118 p134)(includes o118 p145)(includes o118 p195)(includes o118 p210)(includes o118 p265)

(waiting o119)
(includes o119 p36)(includes o119 p47)(includes o119 p60)(includes o119 p89)(includes o119 p90)(includes o119 p97)(includes o119 p102)(includes o119 p113)(includes o119 p123)(includes o119 p127)(includes o119 p135)(includes o119 p149)(includes o119 p175)(includes o119 p183)(includes o119 p186)(includes o119 p189)(includes o119 p196)(includes o119 p211)(includes o119 p251)(includes o119 p255)(includes o119 p262)

(waiting o120)
(includes o120 p20)(includes o120 p81)(includes o120 p106)(includes o120 p132)(includes o120 p140)(includes o120 p141)

(waiting o121)
(includes o121 p2)(includes o121 p92)(includes o121 p113)(includes o121 p139)(includes o121 p181)(includes o121 p281)

(waiting o122)
(includes o122 p44)(includes o122 p96)(includes o122 p102)(includes o122 p107)(includes o122 p124)(includes o122 p141)(includes o122 p150)(includes o122 p154)(includes o122 p160)(includes o122 p231)

(waiting o123)
(includes o123 p62)(includes o123 p86)(includes o123 p115)(includes o123 p145)(includes o123 p291)

(waiting o124)
(includes o124 p74)(includes o124 p152)(includes o124 p161)(includes o124 p286)

(waiting o125)
(includes o125 p53)(includes o125 p74)(includes o125 p100)(includes o125 p110)(includes o125 p120)(includes o125 p123)(includes o125 p149)(includes o125 p155)(includes o125 p160)(includes o125 p211)

(waiting o126)
(includes o126 p11)(includes o126 p66)(includes o126 p108)(includes o126 p110)(includes o126 p120)(includes o126 p138)(includes o126 p185)(includes o126 p187)(includes o126 p203)(includes o126 p232)

(waiting o127)
(includes o127 p1)(includes o127 p78)(includes o127 p122)(includes o127 p130)(includes o127 p153)(includes o127 p161)(includes o127 p168)(includes o127 p310)(includes o127 p328)

(waiting o128)
(includes o128 p16)(includes o128 p29)(includes o128 p62)(includes o128 p92)(includes o128 p120)(includes o128 p212)

(waiting o129)
(includes o129 p81)(includes o129 p95)(includes o129 p100)(includes o129 p136)(includes o129 p141)(includes o129 p153)(includes o129 p157)(includes o129 p181)(includes o129 p184)(includes o129 p230)

(waiting o130)
(includes o130 p20)(includes o130 p50)(includes o130 p72)(includes o130 p86)(includes o130 p90)(includes o130 p91)(includes o130 p94)(includes o130 p102)(includes o130 p108)(includes o130 p137)(includes o130 p161)(includes o130 p201)(includes o130 p228)(includes o130 p282)

(waiting o131)
(includes o131 p95)(includes o131 p119)(includes o131 p190)(includes o131 p200)(includes o131 p260)(includes o131 p296)

(waiting o132)
(includes o132 p93)(includes o132 p103)(includes o132 p115)(includes o132 p129)(includes o132 p137)(includes o132 p182)

(waiting o133)
(includes o133 p38)(includes o133 p82)(includes o133 p93)(includes o133 p98)(includes o133 p110)(includes o133 p113)(includes o133 p145)(includes o133 p153)(includes o133 p170)(includes o133 p183)(includes o133 p196)(includes o133 p197)(includes o133 p203)(includes o133 p208)(includes o133 p290)

(waiting o134)
(includes o134 p104)(includes o134 p105)(includes o134 p124)(includes o134 p136)(includes o134 p138)(includes o134 p141)(includes o134 p152)(includes o134 p176)(includes o134 p197)(includes o134 p206)(includes o134 p219)(includes o134 p230)(includes o134 p289)

(waiting o135)
(includes o135 p72)(includes o135 p75)(includes o135 p111)(includes o135 p116)(includes o135 p141)(includes o135 p151)(includes o135 p174)(includes o135 p175)(includes o135 p190)(includes o135 p229)(includes o135 p263)

(waiting o136)
(includes o136 p24)(includes o136 p36)(includes o136 p43)(includes o136 p50)(includes o136 p107)(includes o136 p117)(includes o136 p126)(includes o136 p164)(includes o136 p178)(includes o136 p217)

(waiting o137)
(includes o137 p63)(includes o137 p105)(includes o137 p122)(includes o137 p130)(includes o137 p140)(includes o137 p153)(includes o137 p166)(includes o137 p193)(includes o137 p219)(includes o137 p226)(includes o137 p277)(includes o137 p299)

(waiting o138)
(includes o138 p107)(includes o138 p145)(includes o138 p146)(includes o138 p163)(includes o138 p184)(includes o138 p196)(includes o138 p325)

(waiting o139)
(includes o139 p11)(includes o139 p81)(includes o139 p94)(includes o139 p95)(includes o139 p105)(includes o139 p118)(includes o139 p119)(includes o139 p144)(includes o139 p199)(includes o139 p281)(includes o139 p298)(includes o139 p301)(includes o139 p324)

(waiting o140)
(includes o140 p101)(includes o140 p117)(includes o140 p143)(includes o140 p145)(includes o140 p147)(includes o140 p165)(includes o140 p189)(includes o140 p261)

(waiting o141)
(includes o141 p43)(includes o141 p121)(includes o141 p133)(includes o141 p137)(includes o141 p148)(includes o141 p151)(includes o141 p178)(includes o141 p185)(includes o141 p206)

(waiting o142)
(includes o142 p69)(includes o142 p71)(includes o142 p73)(includes o142 p91)(includes o142 p106)(includes o142 p113)(includes o142 p152)(includes o142 p164)(includes o142 p166)(includes o142 p194)(includes o142 p227)

(waiting o143)
(includes o143 p69)(includes o143 p86)(includes o143 p104)(includes o143 p143)(includes o143 p145)(includes o143 p157)(includes o143 p183)(includes o143 p196)(includes o143 p213)(includes o143 p249)

(waiting o144)
(includes o144 p76)(includes o144 p88)(includes o144 p101)(includes o144 p106)(includes o144 p117)(includes o144 p158)(includes o144 p160)(includes o144 p208)(includes o144 p219)(includes o144 p319)

(waiting o145)
(includes o145 p132)(includes o145 p133)(includes o145 p149)(includes o145 p154)(includes o145 p183)(includes o145 p194)(includes o145 p223)(includes o145 p229)(includes o145 p238)

(waiting o146)
(includes o146 p32)(includes o146 p63)(includes o146 p73)(includes o146 p88)(includes o146 p127)(includes o146 p142)(includes o146 p145)(includes o146 p150)(includes o146 p162)(includes o146 p180)

(waiting o147)
(includes o147 p67)(includes o147 p113)(includes o147 p118)(includes o147 p119)(includes o147 p131)(includes o147 p141)(includes o147 p243)(includes o147 p254)

(waiting o148)
(includes o148 p106)(includes o148 p140)(includes o148 p144)(includes o148 p147)(includes o148 p149)(includes o148 p151)(includes o148 p157)(includes o148 p175)(includes o148 p190)

(waiting o149)
(includes o149 p84)(includes o149 p85)(includes o149 p111)(includes o149 p117)(includes o149 p139)(includes o149 p165)(includes o149 p173)(includes o149 p174)(includes o149 p329)

(waiting o150)
(includes o150 p49)(includes o150 p89)(includes o150 p115)(includes o150 p138)(includes o150 p170)(includes o150 p173)(includes o150 p177)(includes o150 p195)(includes o150 p267)

(waiting o151)
(includes o151 p22)(includes o151 p54)(includes o151 p99)(includes o151 p112)(includes o151 p180)(includes o151 p188)(includes o151 p213)(includes o151 p274)

(waiting o152)
(includes o152 p15)(includes o152 p33)(includes o152 p95)(includes o152 p165)(includes o152 p167)(includes o152 p203)

(waiting o153)
(includes o153 p40)(includes o153 p101)(includes o153 p123)(includes o153 p131)(includes o153 p133)(includes o153 p143)(includes o153 p167)(includes o153 p168)(includes o153 p171)(includes o153 p188)(includes o153 p237)

(waiting o154)
(includes o154 p114)(includes o154 p125)(includes o154 p151)(includes o154 p154)(includes o154 p176)(includes o154 p178)(includes o154 p201)(includes o154 p253)(includes o154 p312)

(waiting o155)
(includes o155 p45)(includes o155 p139)(includes o155 p154)(includes o155 p177)(includes o155 p178)(includes o155 p189)(includes o155 p254)(includes o155 p256)(includes o155 p262)

(waiting o156)
(includes o156 p8)(includes o156 p114)(includes o156 p137)(includes o156 p149)(includes o156 p164)(includes o156 p169)(includes o156 p205)(includes o156 p263)(includes o156 p284)(includes o156 p326)

(waiting o157)
(includes o157 p111)(includes o157 p131)(includes o157 p133)(includes o157 p136)(includes o157 p144)(includes o157 p146)(includes o157 p153)(includes o157 p155)(includes o157 p164)(includes o157 p193)(includes o157 p207)(includes o157 p250)(includes o157 p260)(includes o157 p264)

(waiting o158)
(includes o158 p53)(includes o158 p72)(includes o158 p92)(includes o158 p122)(includes o158 p125)(includes o158 p170)(includes o158 p177)(includes o158 p187)(includes o158 p223)(includes o158 p264)(includes o158 p327)

(waiting o159)
(includes o159 p134)(includes o159 p140)(includes o159 p270)(includes o159 p290)

(waiting o160)
(includes o160 p90)(includes o160 p96)(includes o160 p208)(includes o160 p313)

(waiting o161)
(includes o161 p62)(includes o161 p126)(includes o161 p169)(includes o161 p182)(includes o161 p199)(includes o161 p205)(includes o161 p216)(includes o161 p217)(includes o161 p218)(includes o161 p300)

(waiting o162)
(includes o162 p108)(includes o162 p127)(includes o162 p131)(includes o162 p157)(includes o162 p174)(includes o162 p184)(includes o162 p188)(includes o162 p230)(includes o162 p263)(includes o162 p292)(includes o162 p323)

(waiting o163)
(includes o163 p1)(includes o163 p18)(includes o163 p78)(includes o163 p140)(includes o163 p149)(includes o163 p162)(includes o163 p187)(includes o163 p205)(includes o163 p208)(includes o163 p215)(includes o163 p244)

(waiting o164)
(includes o164 p157)(includes o164 p179)(includes o164 p205)

(waiting o165)
(includes o165 p83)(includes o165 p132)(includes o165 p141)(includes o165 p210)

(waiting o166)
(includes o166 p99)(includes o166 p142)(includes o166 p143)(includes o166 p172)(includes o166 p201)(includes o166 p241)

(waiting o167)
(includes o167 p43)(includes o167 p91)(includes o167 p130)(includes o167 p148)(includes o167 p159)(includes o167 p181)(includes o167 p191)(includes o167 p277)

(waiting o168)
(includes o168 p31)(includes o168 p53)(includes o168 p76)(includes o168 p142)(includes o168 p156)(includes o168 p159)(includes o168 p183)(includes o168 p203)(includes o168 p223)(includes o168 p246)

(waiting o169)
(includes o169 p59)(includes o169 p85)(includes o169 p132)(includes o169 p139)(includes o169 p185)(includes o169 p200)(includes o169 p310)(includes o169 p324)

(waiting o170)
(includes o170 p3)(includes o170 p62)(includes o170 p151)(includes o170 p154)(includes o170 p187)(includes o170 p188)(includes o170 p231)(includes o170 p238)(includes o170 p250)(includes o170 p258)

(waiting o171)
(includes o171 p134)(includes o171 p148)(includes o171 p162)(includes o171 p181)(includes o171 p188)(includes o171 p194)(includes o171 p217)

(waiting o172)
(includes o172 p47)(includes o172 p113)(includes o172 p135)(includes o172 p168)(includes o172 p178)(includes o172 p186)(includes o172 p208)(includes o172 p216)(includes o172 p241)(includes o172 p296)(includes o172 p320)

(waiting o173)
(includes o173 p127)(includes o173 p175)(includes o173 p200)(includes o173 p215)(includes o173 p230)(includes o173 p260)(includes o173 p288)

(waiting o174)
(includes o174 p20)(includes o174 p37)(includes o174 p100)(includes o174 p157)(includes o174 p171)(includes o174 p174)(includes o174 p185)(includes o174 p199)(includes o174 p221)(includes o174 p266)

(waiting o175)
(includes o175 p96)(includes o175 p100)(includes o175 p136)(includes o175 p153)(includes o175 p176)(includes o175 p233)

(waiting o176)
(includes o176 p146)(includes o176 p185)(includes o176 p187)(includes o176 p219)(includes o176 p228)(includes o176 p247)

(waiting o177)
(includes o177 p12)(includes o177 p102)(includes o177 p103)(includes o177 p136)(includes o177 p145)(includes o177 p148)(includes o177 p152)(includes o177 p181)(includes o177 p190)(includes o177 p206)(includes o177 p266)(includes o177 p312)

(waiting o178)
(includes o178 p82)(includes o178 p165)(includes o178 p166)(includes o178 p188)(includes o178 p198)(includes o178 p220)(includes o178 p222)

(waiting o179)
(includes o179 p57)(includes o179 p121)(includes o179 p158)(includes o179 p179)(includes o179 p182)(includes o179 p196)(includes o179 p202)(includes o179 p214)(includes o179 p254)

(waiting o180)
(includes o180 p16)(includes o180 p120)(includes o180 p137)(includes o180 p147)(includes o180 p150)(includes o180 p151)(includes o180 p177)(includes o180 p324)

(waiting o181)
(includes o181 p73)(includes o181 p94)(includes o181 p116)(includes o181 p122)(includes o181 p162)(includes o181 p173)(includes o181 p177)(includes o181 p200)(includes o181 p209)(includes o181 p219)(includes o181 p225)(includes o181 p316)

(waiting o182)
(includes o182 p96)(includes o182 p135)(includes o182 p188)(includes o182 p191)(includes o182 p207)(includes o182 p219)

(waiting o183)
(includes o183 p7)(includes o183 p199)(includes o183 p248)

(waiting o184)
(includes o184 p111)(includes o184 p139)(includes o184 p172)(includes o184 p187)(includes o184 p209)(includes o184 p227)(includes o184 p239)(includes o184 p251)

(waiting o185)
(includes o185 p136)(includes o185 p206)(includes o185 p260)(includes o185 p286)

(waiting o186)
(includes o186 p5)(includes o186 p102)(includes o186 p123)(includes o186 p134)(includes o186 p154)(includes o186 p157)(includes o186 p166)(includes o186 p167)(includes o186 p245)(includes o186 p259)

(waiting o187)
(includes o187 p51)(includes o187 p130)(includes o187 p176)(includes o187 p177)(includes o187 p183)(includes o187 p184)(includes o187 p186)(includes o187 p196)(includes o187 p200)(includes o187 p242)(includes o187 p253)(includes o187 p306)

(waiting o188)
(includes o188 p117)(includes o188 p148)(includes o188 p152)(includes o188 p172)(includes o188 p217)(includes o188 p237)(includes o188 p248)(includes o188 p294)

(waiting o189)
(includes o189 p126)(includes o189 p136)(includes o189 p156)(includes o189 p219)

(waiting o190)
(includes o190 p74)(includes o190 p164)(includes o190 p212)(includes o190 p225)(includes o190 p245)(includes o190 p249)(includes o190 p306)(includes o190 p312)

(waiting o191)
(includes o191 p55)(includes o191 p136)(includes o191 p145)(includes o191 p159)(includes o191 p170)(includes o191 p238)(includes o191 p243)(includes o191 p257)

(waiting o192)
(includes o192 p17)(includes o192 p112)(includes o192 p125)(includes o192 p172)(includes o192 p174)(includes o192 p178)(includes o192 p179)(includes o192 p181)(includes o192 p185)(includes o192 p195)(includes o192 p210)(includes o192 p215)(includes o192 p223)(includes o192 p234)

(waiting o193)
(includes o193 p58)(includes o193 p62)(includes o193 p239)(includes o193 p246)(includes o193 p259)(includes o193 p318)

(waiting o194)
(includes o194 p107)(includes o194 p132)(includes o194 p146)(includes o194 p188)(includes o194 p198)(includes o194 p216)(includes o194 p288)(includes o194 p292)(includes o194 p310)

(waiting o195)
(includes o195 p92)(includes o195 p93)(includes o195 p130)(includes o195 p167)(includes o195 p258)(includes o195 p273)

(waiting o196)
(includes o196 p42)(includes o196 p137)(includes o196 p146)(includes o196 p194)(includes o196 p202)(includes o196 p211)(includes o196 p219)(includes o196 p281)

(waiting o197)
(includes o197 p176)(includes o197 p178)(includes o197 p180)(includes o197 p182)(includes o197 p207)(includes o197 p218)(includes o197 p253)

(waiting o198)
(includes o198 p110)(includes o198 p126)(includes o198 p149)(includes o198 p158)(includes o198 p178)(includes o198 p211)(includes o198 p213)(includes o198 p240)

(waiting o199)
(includes o199 p5)(includes o199 p18)(includes o199 p79)(includes o199 p147)(includes o199 p218)(includes o199 p221)(includes o199 p224)

(waiting o200)
(includes o200 p33)(includes o200 p46)(includes o200 p71)(includes o200 p117)(includes o200 p125)(includes o200 p163)(includes o200 p232)(includes o200 p262)(includes o200 p277)

(waiting o201)
(includes o201 p130)(includes o201 p177)(includes o201 p205)(includes o201 p208)(includes o201 p237)(includes o201 p240)

(waiting o202)
(includes o202 p138)(includes o202 p146)(includes o202 p149)(includes o202 p153)(includes o202 p173)(includes o202 p184)(includes o202 p200)(includes o202 p211)(includes o202 p220)(includes o202 p225)(includes o202 p229)(includes o202 p265)

(waiting o203)
(includes o203 p5)(includes o203 p46)(includes o203 p136)(includes o203 p151)(includes o203 p163)(includes o203 p167)(includes o203 p181)(includes o203 p188)(includes o203 p194)(includes o203 p203)(includes o203 p215)(includes o203 p236)(includes o203 p245)(includes o203 p276)(includes o203 p299)(includes o203 p306)

(waiting o204)
(includes o204 p103)(includes o204 p107)(includes o204 p172)(includes o204 p196)(includes o204 p212)(includes o204 p218)(includes o204 p258)(includes o204 p287)

(waiting o205)
(includes o205 p27)(includes o205 p32)(includes o205 p101)(includes o205 p145)(includes o205 p153)(includes o205 p157)(includes o205 p192)(includes o205 p255)(includes o205 p263)(includes o205 p279)

(waiting o206)
(includes o206 p13)(includes o206 p48)(includes o206 p112)(includes o206 p135)(includes o206 p145)(includes o206 p227)(includes o206 p251)(includes o206 p279)(includes o206 p291)(includes o206 p313)

(waiting o207)
(includes o207 p6)(includes o207 p45)(includes o207 p69)(includes o207 p128)(includes o207 p133)(includes o207 p142)(includes o207 p198)(includes o207 p202)(includes o207 p206)(includes o207 p212)(includes o207 p219)(includes o207 p223)(includes o207 p234)(includes o207 p236)(includes o207 p239)(includes o207 p314)

(waiting o208)
(includes o208 p134)(includes o208 p148)(includes o208 p158)(includes o208 p211)(includes o208 p231)(includes o208 p255)(includes o208 p258)

(waiting o209)
(includes o209 p67)(includes o209 p97)(includes o209 p142)(includes o209 p170)(includes o209 p171)(includes o209 p172)(includes o209 p188)(includes o209 p208)(includes o209 p212)(includes o209 p243)(includes o209 p263)(includes o209 p276)

(waiting o210)
(includes o210 p77)(includes o210 p189)(includes o210 p195)(includes o210 p207)(includes o210 p213)(includes o210 p216)(includes o210 p271)

(waiting o211)
(includes o211 p13)(includes o211 p47)(includes o211 p68)(includes o211 p96)(includes o211 p144)(includes o211 p159)(includes o211 p190)(includes o211 p192)(includes o211 p249)(includes o211 p260)

(waiting o212)
(includes o212 p35)(includes o212 p41)(includes o212 p219)(includes o212 p228)(includes o212 p258)(includes o212 p319)

(waiting o213)
(includes o213 p161)(includes o213 p162)(includes o213 p195)(includes o213 p210)(includes o213 p216)(includes o213 p239)(includes o213 p257)(includes o213 p271)(includes o213 p272)(includes o213 p276)

(waiting o214)
(includes o214 p169)(includes o214 p174)(includes o214 p177)(includes o214 p187)(includes o214 p191)(includes o214 p247)(includes o214 p290)(includes o214 p307)

(waiting o215)
(includes o215 p150)(includes o215 p173)

(waiting o216)
(includes o216 p110)(includes o216 p111)(includes o216 p175)(includes o216 p178)(includes o216 p183)(includes o216 p196)(includes o216 p202)(includes o216 p231)(includes o216 p239)(includes o216 p246)(includes o216 p249)(includes o216 p251)(includes o216 p252)(includes o216 p256)(includes o216 p272)(includes o216 p292)(includes o216 p322)

(waiting o217)
(includes o217 p40)(includes o217 p62)(includes o217 p141)(includes o217 p216)(includes o217 p259)

(waiting o218)
(includes o218 p70)(includes o218 p75)(includes o218 p102)(includes o218 p156)(includes o218 p177)(includes o218 p182)(includes o218 p187)(includes o218 p203)(includes o218 p209)(includes o218 p249)(includes o218 p256)(includes o218 p268)(includes o218 p271)(includes o218 p278)(includes o218 p285)

(waiting o219)
(includes o219 p69)(includes o219 p213)(includes o219 p238)(includes o219 p286)(includes o219 p326)

(waiting o220)
(includes o220 p35)(includes o220 p120)(includes o220 p143)(includes o220 p198)(includes o220 p202)(includes o220 p255)(includes o220 p276)(includes o220 p286)(includes o220 p326)

(waiting o221)
(includes o221 p46)(includes o221 p114)(includes o221 p162)(includes o221 p174)(includes o221 p179)(includes o221 p191)(includes o221 p199)(includes o221 p200)(includes o221 p202)(includes o221 p215)(includes o221 p242)(includes o221 p245)(includes o221 p254)(includes o221 p276)(includes o221 p278)(includes o221 p286)

(waiting o222)
(includes o222 p35)(includes o222 p181)(includes o222 p187)(includes o222 p191)(includes o222 p197)(includes o222 p204)(includes o222 p221)(includes o222 p242)(includes o222 p248)(includes o222 p257)(includes o222 p259)(includes o222 p260)

(waiting o223)
(includes o223 p99)(includes o223 p123)(includes o223 p136)(includes o223 p148)(includes o223 p154)(includes o223 p168)(includes o223 p173)(includes o223 p188)(includes o223 p191)(includes o223 p213)(includes o223 p222)(includes o223 p241)(includes o223 p259)(includes o223 p307)

(waiting o224)
(includes o224 p17)(includes o224 p68)(includes o224 p123)(includes o224 p136)(includes o224 p141)(includes o224 p144)(includes o224 p218)(includes o224 p279)

(waiting o225)
(includes o225 p42)(includes o225 p148)(includes o225 p163)(includes o225 p167)(includes o225 p183)(includes o225 p197)(includes o225 p205)(includes o225 p220)(includes o225 p225)(includes o225 p242)(includes o225 p255)

(waiting o226)
(includes o226 p104)(includes o226 p151)(includes o226 p171)(includes o226 p187)(includes o226 p189)(includes o226 p197)(includes o226 p281)(includes o226 p287)

(waiting o227)
(includes o227 p43)(includes o227 p51)(includes o227 p71)(includes o227 p126)(includes o227 p185)(includes o227 p189)(includes o227 p199)(includes o227 p200)(includes o227 p208)(includes o227 p219)(includes o227 p236)(includes o227 p255)

(waiting o228)
(includes o228 p46)(includes o228 p54)(includes o228 p164)(includes o228 p187)(includes o228 p224)(includes o228 p249)(includes o228 p250)

(waiting o229)
(includes o229 p133)(includes o229 p168)(includes o229 p173)(includes o229 p191)(includes o229 p198)(includes o229 p210)(includes o229 p219)(includes o229 p284)(includes o229 p286)(includes o229 p293)(includes o229 p303)

(waiting o230)
(includes o230 p4)(includes o230 p142)(includes o230 p161)(includes o230 p167)(includes o230 p172)(includes o230 p191)(includes o230 p219)(includes o230 p231)(includes o230 p257)(includes o230 p279)

(waiting o231)
(includes o231 p18)(includes o231 p134)(includes o231 p145)(includes o231 p184)(includes o231 p186)(includes o231 p189)(includes o231 p249)(includes o231 p264)

(waiting o232)
(includes o232 p32)(includes o232 p103)(includes o232 p135)(includes o232 p150)(includes o232 p163)(includes o232 p168)(includes o232 p173)(includes o232 p233)(includes o232 p269)(includes o232 p278)(includes o232 p287)(includes o232 p310)(includes o232 p322)(includes o232 p330)

(waiting o233)
(includes o233 p18)(includes o233 p57)(includes o233 p119)(includes o233 p236)(includes o233 p283)(includes o233 p317)(includes o233 p321)

(waiting o234)
(includes o234 p21)(includes o234 p135)(includes o234 p136)(includes o234 p157)(includes o234 p165)(includes o234 p168)(includes o234 p173)(includes o234 p186)(includes o234 p209)(includes o234 p237)(includes o234 p260)(includes o234 p264)(includes o234 p285)(includes o234 p310)

(waiting o235)
(includes o235 p97)(includes o235 p176)(includes o235 p266)(includes o235 p272)(includes o235 p328)

(waiting o236)
(includes o236 p167)(includes o236 p179)(includes o236 p184)(includes o236 p281)(includes o236 p286)

(waiting o237)
(includes o237 p16)(includes o237 p152)(includes o237 p225)(includes o237 p245)

(waiting o238)
(includes o238 p48)(includes o238 p77)(includes o238 p165)(includes o238 p183)(includes o238 p201)(includes o238 p219)(includes o238 p276)(includes o238 p279)(includes o238 p296)

(waiting o239)
(includes o239 p101)(includes o239 p113)(includes o239 p224)(includes o239 p262)(includes o239 p268)(includes o239 p270)(includes o239 p296)(includes o239 p318)

(waiting o240)
(includes o240 p189)(includes o240 p198)(includes o240 p199)(includes o240 p216)(includes o240 p227)(includes o240 p249)(includes o240 p259)(includes o240 p268)(includes o240 p272)(includes o240 p280)(includes o240 p313)

(waiting o241)
(includes o241 p68)(includes o241 p89)(includes o241 p167)(includes o241 p224)(includes o241 p250)(includes o241 p279)(includes o241 p284)(includes o241 p320)

(waiting o242)
(includes o242 p26)(includes o242 p103)(includes o242 p149)(includes o242 p164)(includes o242 p201)(includes o242 p207)(includes o242 p208)(includes o242 p234)(includes o242 p279)(includes o242 p283)(includes o242 p287)(includes o242 p294)

(waiting o243)
(includes o243 p14)(includes o243 p46)(includes o243 p109)(includes o243 p127)(includes o243 p149)(includes o243 p207)(includes o243 p214)(includes o243 p232)(includes o243 p281)

(waiting o244)
(includes o244 p166)(includes o244 p194)(includes o244 p199)(includes o244 p211)(includes o244 p278)

(waiting o245)
(includes o245 p4)(includes o245 p7)(includes o245 p58)(includes o245 p65)(includes o245 p110)(includes o245 p156)(includes o245 p194)(includes o245 p214)(includes o245 p253)(includes o245 p261)(includes o245 p276)(includes o245 p280)(includes o245 p310)(includes o245 p320)

(waiting o246)
(includes o246 p17)(includes o246 p83)(includes o246 p209)(includes o246 p232)(includes o246 p241)

(waiting o247)
(includes o247 p48)(includes o247 p154)(includes o247 p159)(includes o247 p173)(includes o247 p193)(includes o247 p201)(includes o247 p229)(includes o247 p247)(includes o247 p254)(includes o247 p278)(includes o247 p283)(includes o247 p285)(includes o247 p300)

(waiting o248)
(includes o248 p44)(includes o248 p188)(includes o248 p197)(includes o248 p208)(includes o248 p234)(includes o248 p251)(includes o248 p253)(includes o248 p254)

(waiting o249)
(includes o249 p21)(includes o249 p172)(includes o249 p229)(includes o249 p235)(includes o249 p257)(includes o249 p270)(includes o249 p324)

(waiting o250)
(includes o250 p99)(includes o250 p141)(includes o250 p188)(includes o250 p189)(includes o250 p247)(includes o250 p249)(includes o250 p269)(includes o250 p284)(includes o250 p314)

(waiting o251)
(includes o251 p45)(includes o251 p127)(includes o251 p139)(includes o251 p152)(includes o251 p211)(includes o251 p237)(includes o251 p265)

(waiting o252)
(includes o252 p45)(includes o252 p146)(includes o252 p154)(includes o252 p180)(includes o252 p214)(includes o252 p249)(includes o252 p250)(includes o252 p268)(includes o252 p279)(includes o252 p284)

(waiting o253)
(includes o253 p105)(includes o253 p114)(includes o253 p164)(includes o253 p170)(includes o253 p211)(includes o253 p219)(includes o253 p234)(includes o253 p244)(includes o253 p276)

(waiting o254)
(includes o254 p69)(includes o254 p81)(includes o254 p187)(includes o254 p230)(includes o254 p238)(includes o254 p266)(includes o254 p290)(includes o254 p292)(includes o254 p320)(includes o254 p327)

(waiting o255)
(includes o255 p32)(includes o255 p122)(includes o255 p184)(includes o255 p200)(includes o255 p207)(includes o255 p215)(includes o255 p216)(includes o255 p233)(includes o255 p247)(includes o255 p262)(includes o255 p283)(includes o255 p295)(includes o255 p301)(includes o255 p322)

(waiting o256)
(includes o256 p33)(includes o256 p99)(includes o256 p171)(includes o256 p188)(includes o256 p192)(includes o256 p212)(includes o256 p245)(includes o256 p246)(includes o256 p266)(includes o256 p269)(includes o256 p281)(includes o256 p304)(includes o256 p319)(includes o256 p321)

(waiting o257)
(includes o257 p30)(includes o257 p67)(includes o257 p81)(includes o257 p137)(includes o257 p195)(includes o257 p208)(includes o257 p219)(includes o257 p224)(includes o257 p258)(includes o257 p285)(includes o257 p303)(includes o257 p307)(includes o257 p308)

(waiting o258)
(includes o258 p182)(includes o258 p192)(includes o258 p201)(includes o258 p203)(includes o258 p221)(includes o258 p223)(includes o258 p243)(includes o258 p261)(includes o258 p263)(includes o258 p296)(includes o258 p317)

(waiting o259)
(includes o259 p103)(includes o259 p177)(includes o259 p218)(includes o259 p241)(includes o259 p242)(includes o259 p244)(includes o259 p261)(includes o259 p289)(includes o259 p304)(includes o259 p312)

(waiting o260)
(includes o260 p3)(includes o260 p27)(includes o260 p182)(includes o260 p183)(includes o260 p241)(includes o260 p244)(includes o260 p279)(includes o260 p282)(includes o260 p294)(includes o260 p305)

(waiting o261)
(includes o261 p2)(includes o261 p103)(includes o261 p214)(includes o261 p248)(includes o261 p252)(includes o261 p260)(includes o261 p272)(includes o261 p298)(includes o261 p316)(includes o261 p329)

(waiting o262)
(includes o262 p91)(includes o262 p185)(includes o262 p201)(includes o262 p227)(includes o262 p238)(includes o262 p247)(includes o262 p259)(includes o262 p261)(includes o262 p269)(includes o262 p279)(includes o262 p291)

(waiting o263)
(includes o263 p59)(includes o263 p74)(includes o263 p117)(includes o263 p183)(includes o263 p203)(includes o263 p222)(includes o263 p280)(includes o263 p308)(includes o263 p312)

(waiting o264)
(includes o264 p70)(includes o264 p91)(includes o264 p94)(includes o264 p95)(includes o264 p217)(includes o264 p239)(includes o264 p250)(includes o264 p252)(includes o264 p270)

(waiting o265)
(includes o265 p111)(includes o265 p204)(includes o265 p225)(includes o265 p243)(includes o265 p263)(includes o265 p264)(includes o265 p279)(includes o265 p304)(includes o265 p315)

(waiting o266)
(includes o266 p75)(includes o266 p125)(includes o266 p208)(includes o266 p213)(includes o266 p232)(includes o266 p251)(includes o266 p259)(includes o266 p280)(includes o266 p289)(includes o266 p296)(includes o266 p298)(includes o266 p306)

(waiting o267)
(includes o267 p91)(includes o267 p233)(includes o267 p243)(includes o267 p260)(includes o267 p277)(includes o267 p289)(includes o267 p310)(includes o267 p318)

(waiting o268)
(includes o268 p246)(includes o268 p253)(includes o268 p282)(includes o268 p288)(includes o268 p291)(includes o268 p297)(includes o268 p307)

(waiting o269)
(includes o269 p113)(includes o269 p225)(includes o269 p267)

(waiting o270)
(includes o270 p11)(includes o270 p125)(includes o270 p214)(includes o270 p228)(includes o270 p231)(includes o270 p236)(includes o270 p252)(includes o270 p302)(includes o270 p326)

(waiting o271)
(includes o271 p32)(includes o271 p126)(includes o271 p203)(includes o271 p206)(includes o271 p222)(includes o271 p243)(includes o271 p256)(includes o271 p278)(includes o271 p315)(includes o271 p330)

(waiting o272)
(includes o272 p53)(includes o272 p103)(includes o272 p118)(includes o272 p123)(includes o272 p241)(includes o272 p242)(includes o272 p257)(includes o272 p290)(includes o272 p326)

(waiting o273)
(includes o273 p95)(includes o273 p190)(includes o273 p202)(includes o273 p221)(includes o273 p248)(includes o273 p269)(includes o273 p292)(includes o273 p317)

(waiting o274)
(includes o274 p8)(includes o274 p309)(includes o274 p319)

(waiting o275)
(includes o275 p43)(includes o275 p202)(includes o275 p270)(includes o275 p277)(includes o275 p286)

(waiting o276)
(includes o276 p206)(includes o276 p229)(includes o276 p257)(includes o276 p293)

(waiting o277)
(includes o277 p54)(includes o277 p65)(includes o277 p121)(includes o277 p184)(includes o277 p187)(includes o277 p215)(includes o277 p236)(includes o277 p241)(includes o277 p255)(includes o277 p262)(includes o277 p273)

(waiting o278)
(includes o278 p31)(includes o278 p250)(includes o278 p256)(includes o278 p266)(includes o278 p289)(includes o278 p290)(includes o278 p296)(includes o278 p300)(includes o278 p313)

(waiting o279)
(includes o279 p81)(includes o279 p166)(includes o279 p188)(includes o279 p261)(includes o279 p274)(includes o279 p301)

(waiting o280)
(includes o280 p41)(includes o280 p42)(includes o280 p127)(includes o280 p220)(includes o280 p271)(includes o280 p272)(includes o280 p280)(includes o280 p291)

(waiting o281)
(includes o281 p34)(includes o281 p118)(includes o281 p196)(includes o281 p239)(includes o281 p257)(includes o281 p271)(includes o281 p282)(includes o281 p292)(includes o281 p302)(includes o281 p324)

(waiting o282)
(includes o282 p22)(includes o282 p81)(includes o282 p202)(includes o282 p209)(includes o282 p249)(includes o282 p262)(includes o282 p264)(includes o282 p266)(includes o282 p267)(includes o282 p269)(includes o282 p271)(includes o282 p274)(includes o282 p277)(includes o282 p311)(includes o282 p317)(includes o282 p320)(includes o282 p328)

(waiting o283)
(includes o283 p136)(includes o283 p161)(includes o283 p206)(includes o283 p231)(includes o283 p254)

(waiting o284)
(includes o284 p56)(includes o284 p172)(includes o284 p271)(includes o284 p286)(includes o284 p288)(includes o284 p303)(includes o284 p313)(includes o284 p315)

(waiting o285)
(includes o285 p49)(includes o285 p154)(includes o285 p230)(includes o285 p254)(includes o285 p259)(includes o285 p293)(includes o285 p306)(includes o285 p322)

(waiting o286)
(includes o286 p34)(includes o286 p167)(includes o286 p221)(includes o286 p241)(includes o286 p282)(includes o286 p311)(includes o286 p319)

(waiting o287)
(includes o287 p118)(includes o287 p140)(includes o287 p145)(includes o287 p200)(includes o287 p208)(includes o287 p219)(includes o287 p278)(includes o287 p291)

(waiting o288)
(includes o288 p192)(includes o288 p217)(includes o288 p253)(includes o288 p256)(includes o288 p261)(includes o288 p276)(includes o288 p312)

(waiting o289)
(includes o289 p37)(includes o289 p116)(includes o289 p146)(includes o289 p195)(includes o289 p245)(includes o289 p277)(includes o289 p302)(includes o289 p309)(includes o289 p324)

(waiting o290)
(includes o290 p149)(includes o290 p190)(includes o290 p206)(includes o290 p262)(includes o290 p263)(includes o290 p293)(includes o290 p301)(includes o290 p316)

(waiting o291)
(includes o291 p17)(includes o291 p82)(includes o291 p94)(includes o291 p250)(includes o291 p277)(includes o291 p292)(includes o291 p309)(includes o291 p313)(includes o291 p326)

(waiting o292)
(includes o292 p29)(includes o292 p63)(includes o292 p65)(includes o292 p180)(includes o292 p194)(includes o292 p219)(includes o292 p228)(includes o292 p237)(includes o292 p302)(includes o292 p311)

(waiting o293)
(includes o293 p78)(includes o293 p91)(includes o293 p238)(includes o293 p241)(includes o293 p280)(includes o293 p283)(includes o293 p314)

(waiting o294)
(includes o294 p243)(includes o294 p270)(includes o294 p283)(includes o294 p289)(includes o294 p300)(includes o294 p304)(includes o294 p307)

(waiting o295)
(includes o295 p71)(includes o295 p261)(includes o295 p272)(includes o295 p278)(includes o295 p279)(includes o295 p309)

(waiting o296)
(includes o296 p239)(includes o296 p250)(includes o296 p298)

(waiting o297)
(includes o297 p31)(includes o297 p135)(includes o297 p229)(includes o297 p264)(includes o297 p265)(includes o297 p310)(includes o297 p316)(includes o297 p322)

(waiting o298)
(includes o298 p256)(includes o298 p264)(includes o298 p281)(includes o298 p297)(includes o298 p303)(includes o298 p322)

(waiting o299)
(includes o299 p53)(includes o299 p99)(includes o299 p206)(includes o299 p224)(includes o299 p287)(includes o299 p300)

(waiting o300)
(includes o300 p108)(includes o300 p174)(includes o300 p288)

(waiting o301)
(includes o301 p113)(includes o301 p115)(includes o301 p246)(includes o301 p275)(includes o301 p288)(includes o301 p303)(includes o301 p318)

(waiting o302)
(includes o302 p89)(includes o302 p119)(includes o302 p212)(includes o302 p215)(includes o302 p225)(includes o302 p284)(includes o302 p301)

(waiting o303)
(includes o303 p35)(includes o303 p169)(includes o303 p241)(includes o303 p306)(includes o303 p308)(includes o303 p328)

(waiting o304)
(includes o304 p166)(includes o304 p194)(includes o304 p231)(includes o304 p260)(includes o304 p266)(includes o304 p267)(includes o304 p268)(includes o304 p285)

(waiting o305)
(includes o305 p234)(includes o305 p265)(includes o305 p267)

(waiting o306)
(includes o306 p7)(includes o306 p214)(includes o306 p247)(includes o306 p256)(includes o306 p265)(includes o306 p272)(includes o306 p297)(includes o306 p300)

(waiting o307)
(includes o307 p51)(includes o307 p298)(includes o307 p320)(includes o307 p322)

(waiting o308)
(includes o308 p190)(includes o308 p212)(includes o308 p234)(includes o308 p254)(includes o308 p281)(includes o308 p294)(includes o308 p300)(includes o308 p305)(includes o308 p315)

(waiting o309)
(includes o309 p56)(includes o309 p78)(includes o309 p233)(includes o309 p252)(includes o309 p274)(includes o309 p277)(includes o309 p280)(includes o309 p299)(includes o309 p325)

(waiting o310)
(includes o310 p9)(includes o310 p65)(includes o310 p77)(includes o310 p245)(includes o310 p266)(includes o310 p276)(includes o310 p281)(includes o310 p283)(includes o310 p292)(includes o310 p295)(includes o310 p319)(includes o310 p328)

(waiting o311)
(includes o311 p37)(includes o311 p75)(includes o311 p157)(includes o311 p230)(includes o311 p237)(includes o311 p252)(includes o311 p273)(includes o311 p276)(includes o311 p316)(includes o311 p320)(includes o311 p330)

(waiting o312)
(includes o312 p30)(includes o312 p36)(includes o312 p212)(includes o312 p226)(includes o312 p247)(includes o312 p254)(includes o312 p272)(includes o312 p276)(includes o312 p278)(includes o312 p288)(includes o312 p299)(includes o312 p302)

(waiting o313)
(includes o313 p128)(includes o313 p213)(includes o313 p238)(includes o313 p253)(includes o313 p292)(includes o313 p319)(includes o313 p320)

(waiting o314)
(includes o314 p93)(includes o314 p136)(includes o314 p144)(includes o314 p191)(includes o314 p193)(includes o314 p254)(includes o314 p255)(includes o314 p261)(includes o314 p271)(includes o314 p308)

(waiting o315)
(includes o315 p54)(includes o315 p57)(includes o315 p103)(includes o315 p139)(includes o315 p158)(includes o315 p226)(includes o315 p295)(includes o315 p306)(includes o315 p310)

(waiting o316)
(includes o316 p42)(includes o316 p87)(includes o316 p199)(includes o316 p218)(includes o316 p236)(includes o316 p242)(includes o316 p320)(includes o316 p330)

(waiting o317)
(includes o317 p62)(includes o317 p211)(includes o317 p218)(includes o317 p245)(includes o317 p300)(includes o317 p330)

(waiting o318)
(includes o318 p276)(includes o318 p284)(includes o318 p291)(includes o318 p321)(includes o318 p326)

(waiting o319)
(includes o319 p99)(includes o319 p172)(includes o319 p256)(includes o319 p268)(includes o319 p277)(includes o319 p279)(includes o319 p301)(includes o319 p304)(includes o319 p319)

(waiting o320)
(includes o320 p34)(includes o320 p58)(includes o320 p234)(includes o320 p268)

(waiting o321)
(includes o321 p26)(includes o321 p102)(includes o321 p108)(includes o321 p280)(includes o321 p288)(includes o321 p295)(includes o321 p298)(includes o321 p318)(includes o321 p324)

(waiting o322)
(includes o322 p51)(includes o322 p137)(includes o322 p189)(includes o322 p258)(includes o322 p274)(includes o322 p293)(includes o322 p300)(includes o322 p305)(includes o322 p314)

(waiting o323)
(includes o323 p90)(includes o323 p178)(includes o323 p269)(includes o323 p287)(includes o323 p302)(includes o323 p310)(includes o323 p317)(includes o323 p322)

(waiting o324)
(includes o324 p117)(includes o324 p167)(includes o324 p244)(includes o324 p256)(includes o324 p260)(includes o324 p272)(includes o324 p303)

(waiting o325)
(includes o325 p9)(includes o325 p122)(includes o325 p127)(includes o325 p145)(includes o325 p322)

(waiting o326)
(includes o326 p102)(includes o326 p120)(includes o326 p265)(includes o326 p282)(includes o326 p306)(includes o326 p308)

(waiting o327)
(includes o327 p43)(includes o327 p94)(includes o327 p95)(includes o327 p242)(includes o327 p254)(includes o327 p292)(includes o327 p310)

(waiting o328)
(includes o328 p77)(includes o328 p89)(includes o328 p245)(includes o328 p293)(includes o328 p310)(includes o328 p316)

(waiting o329)
(includes o329 p318)(includes o329 p329)

(waiting o330)
(includes o330 p120)(includes o330 p159)(includes o330 p263)(includes o330 p277)(includes o330 p308)(includes o330 p313)(includes o330 p315)(includes o330 p316)

(= (total-cost) 0)
)
(:goal
(and
(shipped o1)
(shipped o2)
(shipped o3)
(shipped o4)
(shipped o5)
(shipped o6)
(shipped o7)
(shipped o8)
(shipped o9)
(shipped o10)
(shipped o11)
(shipped o12)
(shipped o13)
(shipped o14)
(shipped o15)
(shipped o16)
(shipped o17)
(shipped o18)
(shipped o19)
(shipped o20)
(shipped o21)
(shipped o22)
(shipped o23)
(shipped o24)
(shipped o25)
(shipped o26)
(shipped o27)
(shipped o28)
(shipped o29)
(shipped o30)
(shipped o31)
(shipped o32)
(shipped o33)
(shipped o34)
(shipped o35)
(shipped o36)
(shipped o37)
(shipped o38)
(shipped o39)
(shipped o40)
(shipped o41)
(shipped o42)
(shipped o43)
(shipped o44)
(shipped o45)
(shipped o46)
(shipped o47)
(shipped o48)
(shipped o49)
(shipped o50)
(shipped o51)
(shipped o52)
(shipped o53)
(shipped o54)
(shipped o55)
(shipped o56)
(shipped o57)
(shipped o58)
(shipped o59)
(shipped o60)
(shipped o61)
(shipped o62)
(shipped o63)
(shipped o64)
(shipped o65)
(shipped o66)
(shipped o67)
(shipped o68)
(shipped o69)
(shipped o70)
(shipped o71)
(shipped o72)
(shipped o73)
(shipped o74)
(shipped o75)
(shipped o76)
(shipped o77)
(shipped o78)
(shipped o79)
(shipped o80)
(shipped o81)
(shipped o82)
(shipped o83)
(shipped o84)
(shipped o85)
(shipped o86)
(shipped o87)
(shipped o88)
(shipped o89)
(shipped o90)
(shipped o91)
(shipped o92)
(shipped o93)
(shipped o94)
(shipped o95)
(shipped o96)
(shipped o97)
(shipped o98)
(shipped o99)
(shipped o100)
(shipped o101)
(shipped o102)
(shipped o103)
(shipped o104)
(shipped o105)
(shipped o106)
(shipped o107)
(shipped o108)
(shipped o109)
(shipped o110)
(shipped o111)
(shipped o112)
(shipped o113)
(shipped o114)
(shipped o115)
(shipped o116)
(shipped o117)
(shipped o118)
(shipped o119)
(shipped o120)
(shipped o121)
(shipped o122)
(shipped o123)
(shipped o124)
(shipped o125)
(shipped o126)
(shipped o127)
(shipped o128)
(shipped o129)
(shipped o130)
(shipped o131)
(shipped o132)
(shipped o133)
(shipped o134)
(shipped o135)
(shipped o136)
(shipped o137)
(shipped o138)
(shipped o139)
(shipped o140)
(shipped o141)
(shipped o142)
(shipped o143)
(shipped o144)
(shipped o145)
(shipped o146)
(shipped o147)
(shipped o148)
(shipped o149)
(shipped o150)
(shipped o151)
(shipped o152)
(shipped o153)
(shipped o154)
(shipped o155)
(shipped o156)
(shipped o157)
(shipped o158)
(shipped o159)
(shipped o160)
(shipped o161)
(shipped o162)
(shipped o163)
(shipped o164)
(shipped o165)
(shipped o166)
(shipped o167)
(shipped o168)
(shipped o169)
(shipped o170)
(shipped o171)
(shipped o172)
(shipped o173)
(shipped o174)
(shipped o175)
(shipped o176)
(shipped o177)
(shipped o178)
(shipped o179)
(shipped o180)
(shipped o181)
(shipped o182)
(shipped o183)
(shipped o184)
(shipped o185)
(shipped o186)
(shipped o187)
(shipped o188)
(shipped o189)
(shipped o190)
(shipped o191)
(shipped o192)
(shipped o193)
(shipped o194)
(shipped o195)
(shipped o196)
(shipped o197)
(shipped o198)
(shipped o199)
(shipped o200)
(shipped o201)
(shipped o202)
(shipped o203)
(shipped o204)
(shipped o205)
(shipped o206)
(shipped o207)
(shipped o208)
(shipped o209)
(shipped o210)
(shipped o211)
(shipped o212)
(shipped o213)
(shipped o214)
(shipped o215)
(shipped o216)
(shipped o217)
(shipped o218)
(shipped o219)
(shipped o220)
(shipped o221)
(shipped o222)
(shipped o223)
(shipped o224)
(shipped o225)
(shipped o226)
(shipped o227)
(shipped o228)
(shipped o229)
(shipped o230)
(shipped o231)
(shipped o232)
(shipped o233)
(shipped o234)
(shipped o235)
(shipped o236)
(shipped o237)
(shipped o238)
(shipped o239)
(shipped o240)
(shipped o241)
(shipped o242)
(shipped o243)
(shipped o244)
(shipped o245)
(shipped o246)
(shipped o247)
(shipped o248)
(shipped o249)
(shipped o250)
(shipped o251)
(shipped o252)
(shipped o253)
(shipped o254)
(shipped o255)
(shipped o256)
(shipped o257)
(shipped o258)
(shipped o259)
(shipped o260)
(shipped o261)
(shipped o262)
(shipped o263)
(shipped o264)
(shipped o265)
(shipped o266)
(shipped o267)
(shipped o268)
(shipped o269)
(shipped o270)
(shipped o271)
(shipped o272)
(shipped o273)
(shipped o274)
(shipped o275)
(shipped o276)
(shipped o277)
(shipped o278)
(shipped o279)
(shipped o280)
(shipped o281)
(shipped o282)
(shipped o283)
(shipped o284)
(shipped o285)
(shipped o286)
(shipped o287)
(shipped o288)
(shipped o289)
(shipped o290)
(shipped o291)
(shipped o292)
(shipped o293)
(shipped o294)
(shipped o295)
(shipped o296)
(shipped o297)
(shipped o298)
(shipped o299)
(shipped o300)
(shipped o301)
(shipped o302)
(shipped o303)
(shipped o304)
(shipped o305)
(shipped o306)
(shipped o307)
(shipped o308)
(shipped o309)
(shipped o310)
(shipped o311)
(shipped o312)
(shipped o313)
(shipped o314)
(shipped o315)
(shipped o316)
(shipped o317)
(shipped o318)
(shipped o319)
(shipped o320)
(shipped o321)
(shipped o322)
(shipped o323)
(shipped o324)
(shipped o325)
(shipped o326)
(shipped o327)
(shipped o328)
(shipped o329)
(shipped o330)
))
(:metric minimize (total-cost))

)

