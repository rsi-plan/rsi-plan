(define (problem os)
(:domain openstacks-sequencedstrips-nonADL)
(:objects
n0 n1 n2 n3 n4 n5 n6 n7 n8 n9 n10 n11 n12 n13 n14 n15 n16 n17 n18 n19 n20 n21 n22 n23 n24 n25 n26 n27 n28 n29 n30 n31 n32 n33 n34 n35 n36 n37 n38 n39 n40 n41 n42 n43 n44 n45 n46 n47 n48 n49 n50 n51 n52 n53 n54 n55 n56 n57 n58 n59 n60 n61 n62 n63 n64 n65 n66 n67 n68 n69 n70 n71 n72 n73 n74 n75 n76 n77 n78 n79 n80 n81 n82 n83 n84 n85 n86 n87 n88 n89 n90 n91 n92 n93 n94 n95 n96 n97 n98 n99 n100 n101 n102 n103 n104 n105 n106 n107 n108 n109 n110 n111 n112 n113 n114 n115 n116 n117 n118 n119 n120 n121 n122 n123 n124 n125 n126 n127 n128 n129 n130 n131 n132 n133 n134 n135 n136 n137 n138 n139 n140 n141 n142 n143 n144 n145 n146 n147 n148 n149 n150 n151 n152 n153 n154 n155 n156 n157 n158 n159 n160 n161 n162 n163 n164 n165 n166 n167 n168 n169 n170 n171 n172 n173 n174 n175 n176 n177 n178 n179 n180 n181 n182 n183 n184 n185 n186 n187 n188 n189 n190 n191 n192 n193 n194 n195 n196 n197 n198 n199 n200 n201 n202 n203 n204 n205 n206 n207 n208 n209 n210 n211 n212 n213 n214 n215 n216 n217 n218 n219 n220 n221 n222 n223 n224 n225 n226 n227 n228 n229 n230 n231 n232 n233 n234 n235 n236 n237 n238 n239 n240 n241 n242 n243 n244 n245 n246 n247 n248 n249 n250 n251 n252 n253 n254 n255 n256 n257 n258 n259 n260 n261 n262 n263 n264 n265 n266 n267 n268 n269 n270 n271 n272 n273 n274 n275 n276 n277 n278 n279 n280 n281 n282 n283 n284 n285 n286 n287 n288 n289 n290 n291 n292 n293 n294  - count
)

(:init
(next-count n0 n1) (next-count n1 n2) (next-count n2 n3) (next-count n3 n4) (next-count n4 n5) (next-count n5 n6) (next-count n6 n7) (next-count n7 n8) (next-count n8 n9) (next-count n9 n10) (next-count n10 n11) (next-count n11 n12) (next-count n12 n13) (next-count n13 n14) (next-count n14 n15) (next-count n15 n16) (next-count n16 n17) (next-count n17 n18) (next-count n18 n19) (next-count n19 n20) (next-count n20 n21) (next-count n21 n22) (next-count n22 n23) (next-count n23 n24) (next-count n24 n25) (next-count n25 n26) (next-count n26 n27) (next-count n27 n28) (next-count n28 n29) (next-count n29 n30) (next-count n30 n31) (next-count n31 n32) (next-count n32 n33) (next-count n33 n34) (next-count n34 n35) (next-count n35 n36) (next-count n36 n37) (next-count n37 n38) (next-count n38 n39) (next-count n39 n40) (next-count n40 n41) (next-count n41 n42) (next-count n42 n43) (next-count n43 n44) (next-count n44 n45) (next-count n45 n46) (next-count n46 n47) (next-count n47 n48) (next-count n48 n49) (next-count n49 n50) (next-count n50 n51) (next-count n51 n52) (next-count n52 n53) (next-count n53 n54) (next-count n54 n55) (next-count n55 n56) (next-count n56 n57) (next-count n57 n58) (next-count n58 n59) (next-count n59 n60) (next-count n60 n61) (next-count n61 n62) (next-count n62 n63) (next-count n63 n64) (next-count n64 n65) (next-count n65 n66) (next-count n66 n67) (next-count n67 n68) (next-count n68 n69) (next-count n69 n70) (next-count n70 n71) (next-count n71 n72) (next-count n72 n73) (next-count n73 n74) (next-count n74 n75) (next-count n75 n76) (next-count n76 n77) (next-count n77 n78) (next-count n78 n79) (next-count n79 n80) (next-count n80 n81) (next-count n81 n82) (next-count n82 n83) (next-count n83 n84) (next-count n84 n85) (next-count n85 n86) (next-count n86 n87) (next-count n87 n88) (next-count n88 n89) (next-count n89 n90) (next-count n90 n91) (next-count n91 n92) (next-count n92 n93) (next-count n93 n94) (next-count n94 n95) (next-count n95 n96) (next-count n96 n97) (next-count n97 n98) (next-count n98 n99) (next-count n99 n100) (next-count n100 n101) (next-count n101 n102) (next-count n102 n103) (next-count n103 n104) (next-count n104 n105) (next-count n105 n106) (next-count n106 n107) (next-count n107 n108) (next-count n108 n109) (next-count n109 n110) (next-count n110 n111) (next-count n111 n112) (next-count n112 n113) (next-count n113 n114) (next-count n114 n115) (next-count n115 n116) (next-count n116 n117) (next-count n117 n118) (next-count n118 n119) (next-count n119 n120) (next-count n120 n121) (next-count n121 n122) (next-count n122 n123) (next-count n123 n124) (next-count n124 n125) (next-count n125 n126) (next-count n126 n127) (next-count n127 n128) (next-count n128 n129) (next-count n129 n130) (next-count n130 n131) (next-count n131 n132) (next-count n132 n133) (next-count n133 n134) (next-count n134 n135) (next-count n135 n136) (next-count n136 n137) (next-count n137 n138) (next-count n138 n139) (next-count n139 n140) (next-count n140 n141) (next-count n141 n142) (next-count n142 n143) (next-count n143 n144) (next-count n144 n145) (next-count n145 n146) (next-count n146 n147) (next-count n147 n148) (next-count n148 n149) (next-count n149 n150) (next-count n150 n151) (next-count n151 n152) (next-count n152 n153) (next-count n153 n154) (next-count n154 n155) (next-count n155 n156) (next-count n156 n157) (next-count n157 n158) (next-count n158 n159) (next-count n159 n160) (next-count n160 n161) (next-count n161 n162) (next-count n162 n163) (next-count n163 n164) (next-count n164 n165) (next-count n165 n166) (next-count n166 n167) (next-count n167 n168) (next-count n168 n169) (next-count n169 n170) (next-count n170 n171) (next-count n171 n172) (next-count n172 n173) (next-count n173 n174) (next-count n174 n175) (next-count n175 n176) (next-count n176 n177) (next-count n177 n178) (next-count n178 n179) (next-count n179 n180) (next-count n180 n181) (next-count n181 n182) (next-count n182 n183) (next-count n183 n184) (next-count n184 n185) (next-count n185 n186) (next-count n186 n187) (next-count n187 n188) (next-count n188 n189) (next-count n189 n190) (next-count n190 n191) (next-count n191 n192) (next-count n192 n193) (next-count n193 n194) (next-count n194 n195) (next-count n195 n196) (next-count n196 n197) (next-count n197 n198) (next-count n198 n199) (next-count n199 n200) (next-count n200 n201) (next-count n201 n202) (next-count n202 n203) (next-count n203 n204) (next-count n204 n205) (next-count n205 n206) (next-count n206 n207) (next-count n207 n208) (next-count n208 n209) (next-count n209 n210) (next-count n210 n211) (next-count n211 n212) (next-count n212 n213) (next-count n213 n214) (next-count n214 n215) (next-count n215 n216) (next-count n216 n217) (next-count n217 n218) (next-count n218 n219) (next-count n219 n220) (next-count n220 n221) (next-count n221 n222) (next-count n222 n223) (next-count n223 n224) (next-count n224 n225) (next-count n225 n226) (next-count n226 n227) (next-count n227 n228) (next-count n228 n229) (next-count n229 n230) (next-count n230 n231) (next-count n231 n232) (next-count n232 n233) (next-count n233 n234) (next-count n234 n235) (next-count n235 n236) (next-count n236 n237) (next-count n237 n238) (next-count n238 n239) (next-count n239 n240) (next-count n240 n241) (next-count n241 n242) (next-count n242 n243) (next-count n243 n244) (next-count n244 n245) (next-count n245 n246) (next-count n246 n247) (next-count n247 n248) (next-count n248 n249) (next-count n249 n250) (next-count n250 n251) (next-count n251 n252) (next-count n252 n253) (next-count n253 n254) (next-count n254 n255) (next-count n255 n256) (next-count n256 n257) (next-count n257 n258) (next-count n258 n259) (next-count n259 n260) (next-count n260 n261) (next-count n261 n262) (next-count n262 n263) (next-count n263 n264) (next-count n264 n265) (next-count n265 n266) (next-count n266 n267) (next-count n267 n268) (next-count n268 n269) (next-count n269 n270) (next-count n270 n271) (next-count n271 n272) (next-count n272 n273) (next-count n273 n274) (next-count n274 n275) (next-count n275 n276) (next-count n276 n277) (next-count n277 n278) (next-count n278 n279) (next-count n279 n280) (next-count n280 n281) (next-count n281 n282) (next-count n282 n283) (next-count n283 n284) (next-count n284 n285) (next-count n285 n286) (next-count n286 n287) (next-count n287 n288) (next-count n288 n289) (next-count n289 n290) (next-count n290 n291) (next-count n291 n292) (next-count n292 n293) (next-count n293 n294) 
(stacks-avail n0)

(waiting o1)
(includes o1 p8)(includes o1 p18)(includes o1 p56)(includes o1 p68)(includes o1 p75)(includes o1 p142)

(waiting o2)
(includes o2 p1)(includes o2 p12)(includes o2 p25)(includes o2 p31)(includes o2 p38)(includes o2 p45)(includes o2 p81)(includes o2 p87)(includes o2 p111)(includes o2 p183)

(waiting o3)
(includes o3 p11)(includes o3 p18)(includes o3 p32)(includes o3 p78)(includes o3 p88)(includes o3 p209)(includes o3 p286)

(waiting o4)
(includes o4 p44)(includes o4 p115)(includes o4 p126)(includes o4 p176)(includes o4 p185)(includes o4 p209)(includes o4 p270)

(waiting o5)
(includes o5 p21)(includes o5 p59)(includes o5 p215)(includes o5 p222)(includes o5 p256)(includes o5 p285)

(waiting o6)
(includes o6 p1)(includes o6 p8)(includes o6 p11)(includes o6 p12)(includes o6 p23)(includes o6 p47)(includes o6 p168)(includes o6 p265)

(waiting o7)
(includes o7 p23)(includes o7 p39)(includes o7 p69)

(waiting o8)
(includes o8 p17)(includes o8 p29)(includes o8 p65)(includes o8 p75)(includes o8 p247)

(waiting o9)
(includes o9 p14)(includes o9 p27)(includes o9 p49)(includes o9 p62)(includes o9 p79)(includes o9 p94)

(waiting o10)
(includes o10 p1)(includes o10 p14)(includes o10 p243)

(waiting o11)
(includes o11 p13)(includes o11 p54)(includes o11 p82)(includes o11 p95)(includes o11 p225)(includes o11 p243)

(waiting o12)
(includes o12 p48)(includes o12 p57)(includes o12 p78)(includes o12 p276)

(waiting o13)
(includes o13 p36)(includes o13 p54)(includes o13 p80)(includes o13 p175)(includes o13 p178)

(waiting o14)
(includes o14 p32)(includes o14 p35)(includes o14 p40)(includes o14 p42)(includes o14 p70)(includes o14 p79)(includes o14 p95)(includes o14 p99)(includes o14 p101)(includes o14 p218)

(waiting o15)
(includes o15 p19)(includes o15 p25)(includes o15 p28)(includes o15 p44)(includes o15 p60)(includes o15 p80)(includes o15 p164)

(waiting o16)
(includes o16 p29)(includes o16 p199)(includes o16 p247)

(waiting o17)
(includes o17 p72)(includes o17 p85)(includes o17 p108)(includes o17 p193)(includes o17 p262)(includes o17 p274)

(waiting o18)
(includes o18 p61)(includes o18 p235)(includes o18 p237)

(waiting o19)
(includes o19 p11)(includes o19 p52)(includes o19 p74)(includes o19 p132)(includes o19 p146)

(waiting o20)
(includes o20 p6)(includes o20 p12)(includes o20 p23)(includes o20 p24)(includes o20 p47)(includes o20 p79)(includes o20 p89)(includes o20 p205)

(waiting o21)
(includes o21 p6)(includes o21 p31)(includes o21 p43)(includes o21 p60)(includes o21 p68)(includes o21 p126)(includes o21 p163)(includes o21 p198)(includes o21 p199)(includes o21 p270)

(waiting o22)
(includes o22 p21)(includes o22 p32)(includes o22 p44)(includes o22 p46)(includes o22 p51)(includes o22 p63)(includes o22 p66)(includes o22 p124)(includes o22 p175)(includes o22 p218)

(waiting o23)
(includes o23 p5)(includes o23 p35)(includes o23 p37)(includes o23 p89)(includes o23 p294)

(waiting o24)
(includes o24 p11)(includes o24 p16)(includes o24 p41)(includes o24 p46)(includes o24 p113)(includes o24 p264)

(waiting o25)
(includes o25 p12)(includes o25 p39)(includes o25 p55)(includes o25 p66)(includes o25 p125)(includes o25 p151)(includes o25 p288)

(waiting o26)
(includes o26 p16)(includes o26 p27)(includes o26 p44)(includes o26 p75)

(waiting o27)
(includes o27 p48)(includes o27 p69)(includes o27 p93)(includes o27 p135)(includes o27 p180)(includes o27 p232)

(waiting o28)
(includes o28 p24)(includes o28 p48)(includes o28 p278)

(waiting o29)
(includes o29 p33)(includes o29 p48)(includes o29 p63)(includes o29 p69)(includes o29 p71)(includes o29 p86)(includes o29 p94)(includes o29 p113)(includes o29 p144)(includes o29 p180)(includes o29 p210)(includes o29 p264)

(waiting o30)
(includes o30 p39)(includes o30 p67)(includes o30 p73)(includes o30 p115)(includes o30 p251)

(waiting o31)
(includes o31 p14)(includes o31 p24)(includes o31 p40)(includes o31 p48)(includes o31 p62)(includes o31 p76)(includes o31 p117)(includes o31 p197)

(waiting o32)
(includes o32 p8)(includes o32 p57)(includes o32 p69)(includes o32 p71)(includes o32 p81)(includes o32 p92)

(waiting o33)
(includes o33 p16)(includes o33 p24)(includes o33 p33)(includes o33 p36)(includes o33 p81)(includes o33 p84)(includes o33 p104)(includes o33 p141)(includes o33 p160)(includes o33 p181)(includes o33 p256)(includes o33 p261)(includes o33 p273)

(waiting o34)
(includes o34 p1)(includes o34 p28)(includes o34 p29)(includes o34 p30)(includes o34 p40)(includes o34 p46)(includes o34 p53)(includes o34 p60)(includes o34 p95)(includes o34 p96)(includes o34 p111)(includes o34 p124)(includes o34 p154)(includes o34 p270)

(waiting o35)
(includes o35 p9)(includes o35 p19)(includes o35 p28)(includes o35 p31)(includes o35 p55)(includes o35 p57)(includes o35 p87)(includes o35 p92)(includes o35 p119)

(waiting o36)
(includes o36 p24)(includes o36 p90)(includes o36 p109)(includes o36 p114)(includes o36 p154)

(waiting o37)
(includes o37 p7)(includes o37 p48)(includes o37 p55)(includes o37 p58)(includes o37 p61)(includes o37 p78)(includes o37 p88)

(waiting o38)
(includes o38 p15)(includes o38 p186)(includes o38 p190)

(waiting o39)
(includes o39 p7)(includes o39 p12)(includes o39 p18)(includes o39 p56)(includes o39 p58)(includes o39 p82)(includes o39 p87)(includes o39 p90)(includes o39 p96)(includes o39 p126)(includes o39 p220)(includes o39 p260)(includes o39 p276)

(waiting o40)
(includes o40 p5)(includes o40 p38)(includes o40 p51)(includes o40 p52)(includes o40 p105)(includes o40 p120)(includes o40 p124)(includes o40 p186)

(waiting o41)
(includes o41 p24)(includes o41 p25)(includes o41 p28)(includes o41 p37)(includes o41 p77)(includes o41 p93)(includes o41 p107)(includes o41 p131)(includes o41 p132)(includes o41 p162)

(waiting o42)
(includes o42 p5)(includes o42 p6)(includes o42 p17)(includes o42 p62)(includes o42 p78)(includes o42 p84)(includes o42 p95)(includes o42 p127)(includes o42 p195)(includes o42 p223)(includes o42 p283)(includes o42 p290)

(waiting o43)
(includes o43 p7)(includes o43 p32)(includes o43 p45)(includes o43 p46)(includes o43 p64)(includes o43 p66)(includes o43 p80)(includes o43 p156)(includes o43 p210)

(waiting o44)
(includes o44 p5)(includes o44 p14)(includes o44 p19)(includes o44 p25)(includes o44 p100)(includes o44 p125)(includes o44 p178)(includes o44 p258)

(waiting o45)
(includes o45 p4)(includes o45 p34)(includes o45 p56)(includes o45 p61)(includes o45 p104)(includes o45 p130)(includes o45 p139)

(waiting o46)
(includes o46 p18)(includes o46 p32)(includes o46 p37)(includes o46 p69)(includes o46 p227)

(waiting o47)
(includes o47 p17)(includes o47 p69)(includes o47 p220)(includes o47 p241)(includes o47 p246)(includes o47 p271)(includes o47 p273)

(waiting o48)
(includes o48 p6)(includes o48 p29)(includes o48 p51)(includes o48 p60)(includes o48 p89)(includes o48 p90)(includes o48 p135)(includes o48 p172)

(waiting o49)
(includes o49 p52)(includes o49 p53)(includes o49 p69)

(waiting o50)
(includes o50 p15)(includes o50 p24)(includes o50 p30)(includes o50 p62)(includes o50 p97)

(waiting o51)
(includes o51 p8)(includes o51 p84)(includes o51 p174)

(waiting o52)
(includes o52 p13)(includes o52 p70)(includes o52 p91)(includes o52 p116)(includes o52 p157)(includes o52 p276)

(waiting o53)
(includes o53 p6)(includes o53 p120)

(waiting o54)
(includes o54 p48)(includes o54 p54)(includes o54 p61)(includes o54 p65)(includes o54 p96)(includes o54 p143)

(waiting o55)
(includes o55 p2)(includes o55 p44)(includes o55 p62)(includes o55 p72)(includes o55 p80)(includes o55 p92)(includes o55 p134)(includes o55 p157)(includes o55 p177)

(waiting o56)
(includes o56 p46)(includes o56 p79)(includes o56 p88)(includes o56 p90)(includes o56 p101)(includes o56 p186)(includes o56 p213)

(waiting o57)
(includes o57 p30)(includes o57 p48)(includes o57 p57)(includes o57 p76)(includes o57 p91)(includes o57 p114)(includes o57 p117)(includes o57 p123)(includes o57 p145)(includes o57 p254)

(waiting o58)
(includes o58 p25)(includes o58 p30)(includes o58 p34)(includes o58 p47)(includes o58 p53)(includes o58 p66)(includes o58 p89)(includes o58 p132)(includes o58 p133)(includes o58 p140)(includes o58 p290)

(waiting o59)
(includes o59 p28)(includes o59 p32)(includes o59 p34)(includes o59 p48)(includes o59 p97)(includes o59 p107)(includes o59 p282)

(waiting o60)
(includes o60 p10)(includes o60 p24)(includes o60 p42)(includes o60 p56)(includes o60 p64)(includes o60 p65)(includes o60 p73)(includes o60 p82)(includes o60 p107)(includes o60 p125)(includes o60 p159)(includes o60 p259)(includes o60 p284)

(waiting o61)
(includes o61 p12)(includes o61 p23)(includes o61 p34)(includes o61 p87)(includes o61 p88)(includes o61 p110)(includes o61 p138)(includes o61 p180)(includes o61 p181)(includes o61 p185)(includes o61 p234)

(waiting o62)
(includes o62 p33)(includes o62 p52)(includes o62 p55)(includes o62 p57)(includes o62 p63)(includes o62 p68)(includes o62 p71)(includes o62 p76)(includes o62 p99)(includes o62 p104)(includes o62 p271)(includes o62 p281)

(waiting o63)
(includes o63 p61)(includes o63 p63)(includes o63 p67)(includes o63 p70)(includes o63 p73)(includes o63 p74)(includes o63 p79)(includes o63 p91)(includes o63 p108)(includes o63 p289)

(waiting o64)
(includes o64 p3)(includes o64 p13)(includes o64 p29)(includes o64 p56)(includes o64 p61)(includes o64 p148)(includes o64 p220)

(waiting o65)
(includes o65 p54)(includes o65 p84)(includes o65 p128)(includes o65 p293)

(waiting o66)
(includes o66 p26)(includes o66 p67)(includes o66 p71)(includes o66 p89)(includes o66 p93)(includes o66 p107)(includes o66 p119)(includes o66 p136)(includes o66 p167)(includes o66 p200)

(waiting o67)
(includes o67 p76)(includes o67 p119)(includes o67 p147)(includes o67 p252)

(waiting o68)
(includes o68 p12)(includes o68 p63)(includes o68 p72)(includes o68 p111)(includes o68 p150)(includes o68 p257)

(waiting o69)
(includes o69 p54)(includes o69 p70)(includes o69 p133)(includes o69 p212)(includes o69 p281)

(waiting o70)
(includes o70 p30)(includes o70 p91)(includes o70 p101)(includes o70 p126)(includes o70 p233)

(waiting o71)
(includes o71 p15)(includes o71 p30)(includes o71 p74)(includes o71 p126)(includes o71 p137)(includes o71 p177)(includes o71 p278)

(waiting o72)
(includes o72 p20)(includes o72 p29)(includes o72 p35)(includes o72 p44)(includes o72 p52)(includes o72 p70)(includes o72 p77)(includes o72 p79)(includes o72 p82)(includes o72 p88)(includes o72 p109)(includes o72 p160)

(waiting o73)
(includes o73 p20)(includes o73 p29)(includes o73 p42)(includes o73 p64)(includes o73 p71)(includes o73 p87)(includes o73 p94)(includes o73 p100)(includes o73 p141)(includes o73 p168)

(waiting o74)
(includes o74 p5)(includes o74 p22)(includes o74 p38)(includes o74 p50)(includes o74 p60)(includes o74 p67)(includes o74 p79)

(waiting o75)
(includes o75 p12)(includes o75 p108)(includes o75 p265)

(waiting o76)
(includes o76 p16)(includes o76 p22)(includes o76 p43)(includes o76 p77)(includes o76 p85)(includes o76 p102)(includes o76 p129)

(waiting o77)
(includes o77 p31)(includes o77 p42)(includes o77 p87)(includes o77 p90)(includes o77 p95)(includes o77 p101)(includes o77 p103)(includes o77 p107)(includes o77 p125)(includes o77 p198)

(waiting o78)
(includes o78 p19)(includes o78 p84)(includes o78 p115)(includes o78 p119)(includes o78 p147)(includes o78 p168)

(waiting o79)
(includes o79 p11)(includes o79 p16)(includes o79 p46)(includes o79 p72)(includes o79 p82)(includes o79 p97)(includes o79 p159)(includes o79 p170)

(waiting o80)
(includes o80 p8)(includes o80 p49)(includes o80 p63)(includes o80 p91)(includes o80 p124)(includes o80 p154)(includes o80 p167)(includes o80 p179)(includes o80 p252)

(waiting o81)
(includes o81 p15)(includes o81 p21)(includes o81 p60)(includes o81 p75)(includes o81 p82)(includes o81 p117)(includes o81 p153)(includes o81 p158)(includes o81 p197)(includes o81 p220)(includes o81 p224)

(waiting o82)
(includes o82 p61)(includes o82 p82)(includes o82 p95)

(waiting o83)
(includes o83 p4)(includes o83 p10)(includes o83 p41)(includes o83 p61)(includes o83 p67)(includes o83 p106)(includes o83 p133)(includes o83 p233)(includes o83 p234)(includes o83 p249)(includes o83 p274)

(waiting o84)
(includes o84 p11)(includes o84 p31)(includes o84 p90)(includes o84 p102)(includes o84 p107)(includes o84 p109)(includes o84 p112)(includes o84 p121)(includes o84 p141)(includes o84 p159)(includes o84 p167)(includes o84 p198)(includes o84 p288)

(waiting o85)
(includes o85 p54)(includes o85 p55)(includes o85 p85)(includes o85 p107)(includes o85 p122)(includes o85 p125)(includes o85 p155)

(waiting o86)
(includes o86 p2)(includes o86 p50)(includes o86 p54)(includes o86 p67)(includes o86 p74)(includes o86 p116)(includes o86 p137)(includes o86 p171)(includes o86 p198)(includes o86 p263)(includes o86 p283)

(waiting o87)
(includes o87 p53)(includes o87 p58)(includes o87 p63)(includes o87 p66)(includes o87 p97)(includes o87 p106)(includes o87 p151)(includes o87 p188)

(waiting o88)
(includes o88 p24)(includes o88 p77)(includes o88 p93)(includes o88 p100)(includes o88 p102)(includes o88 p104)(includes o88 p141)(includes o88 p201)

(waiting o89)
(includes o89 p35)(includes o89 p55)(includes o89 p67)(includes o89 p101)(includes o89 p116)(includes o89 p125)(includes o89 p135)

(waiting o90)
(includes o90 p18)(includes o90 p52)(includes o90 p71)(includes o90 p80)(includes o90 p121)(includes o90 p125)(includes o90 p269)(includes o90 p291)

(waiting o91)
(includes o91 p9)(includes o91 p35)(includes o91 p61)(includes o91 p75)(includes o91 p112)(includes o91 p114)(includes o91 p139)(includes o91 p215)

(waiting o92)
(includes o92 p21)(includes o92 p29)(includes o92 p57)(includes o92 p63)(includes o92 p105)(includes o92 p155)

(waiting o93)
(includes o93 p68)(includes o93 p73)(includes o93 p88)(includes o93 p106)(includes o93 p113)(includes o93 p156)(includes o93 p179)(includes o93 p190)(includes o93 p211)(includes o93 p217)(includes o93 p253)

(waiting o94)
(includes o94 p8)(includes o94 p55)(includes o94 p69)(includes o94 p259)(includes o94 p272)(includes o94 p286)

(waiting o95)
(includes o95 p10)(includes o95 p55)(includes o95 p63)(includes o95 p126)(includes o95 p177)(includes o95 p260)

(waiting o96)
(includes o96 p11)(includes o96 p72)(includes o96 p83)(includes o96 p131)(includes o96 p135)(includes o96 p239)

(waiting o97)
(includes o97 p62)(includes o97 p105)(includes o97 p130)(includes o97 p208)(includes o97 p283)

(waiting o98)
(includes o98 p52)(includes o98 p75)(includes o98 p93)(includes o98 p97)(includes o98 p100)(includes o98 p106)(includes o98 p110)(includes o98 p146)(includes o98 p150)(includes o98 p177)

(waiting o99)
(includes o99 p28)(includes o99 p58)(includes o99 p120)(includes o99 p123)(includes o99 p186)(includes o99 p268)(includes o99 p294)

(waiting o100)
(includes o100 p89)(includes o100 p181)

(waiting o101)
(includes o101 p72)(includes o101 p78)(includes o101 p82)(includes o101 p120)(includes o101 p124)(includes o101 p125)(includes o101 p156)

(waiting o102)
(includes o102 p40)(includes o102 p60)(includes o102 p74)(includes o102 p80)(includes o102 p89)(includes o102 p104)(includes o102 p106)(includes o102 p109)(includes o102 p115)(includes o102 p124)(includes o102 p168)

(waiting o103)
(includes o103 p90)(includes o103 p119)(includes o103 p152)(includes o103 p157)(includes o103 p225)(includes o103 p246)

(waiting o104)
(includes o104 p61)(includes o104 p67)(includes o104 p78)(includes o104 p97)(includes o104 p109)(includes o104 p123)(includes o104 p182)(includes o104 p205)

(waiting o105)
(includes o105 p132)(includes o105 p136)(includes o105 p139)(includes o105 p149)(includes o105 p156)(includes o105 p161)(includes o105 p168)

(waiting o106)
(includes o106 p14)(includes o106 p28)(includes o106 p34)(includes o106 p77)(includes o106 p87)(includes o106 p93)(includes o106 p100)(includes o106 p126)(includes o106 p134)(includes o106 p162)(includes o106 p163)(includes o106 p167)(includes o106 p195)(includes o106 p197)(includes o106 p204)(includes o106 p229)

(waiting o107)
(includes o107 p19)(includes o107 p48)(includes o107 p88)(includes o107 p91)(includes o107 p95)(includes o107 p139)

(waiting o108)
(includes o108 p47)(includes o108 p71)(includes o108 p76)(includes o108 p78)(includes o108 p132)(includes o108 p151)(includes o108 p165)(includes o108 p172)(includes o108 p249)(includes o108 p289)(includes o108 p294)

(waiting o109)
(includes o109 p17)(includes o109 p59)(includes o109 p75)(includes o109 p80)(includes o109 p90)(includes o109 p116)(includes o109 p118)(includes o109 p157)(includes o109 p198)

(waiting o110)
(includes o110 p69)(includes o110 p72)(includes o110 p123)(includes o110 p151)(includes o110 p165)(includes o110 p178)(includes o110 p180)(includes o110 p190)(includes o110 p247)

(waiting o111)
(includes o111 p49)(includes o111 p51)(includes o111 p66)(includes o111 p73)(includes o111 p108)(includes o111 p132)(includes o111 p137)(includes o111 p144)(includes o111 p153)(includes o111 p160)(includes o111 p194)(includes o111 p220)

(waiting o112)
(includes o112 p46)(includes o112 p88)(includes o112 p110)(includes o112 p118)(includes o112 p130)(includes o112 p135)(includes o112 p181)(includes o112 p221)(includes o112 p254)(includes o112 p273)

(waiting o113)
(includes o113 p69)(includes o113 p86)(includes o113 p101)(includes o113 p113)(includes o113 p195)(includes o113 p239)(includes o113 p277)

(waiting o114)
(includes o114 p71)(includes o114 p73)(includes o114 p78)(includes o114 p98)(includes o114 p110)(includes o114 p141)(includes o114 p147)(includes o114 p157)(includes o114 p235)

(waiting o115)
(includes o115 p78)(includes o115 p102)(includes o115 p115)(includes o115 p124)(includes o115 p137)(includes o115 p226)(includes o115 p258)

(waiting o116)
(includes o116 p66)(includes o116 p110)(includes o116 p134)(includes o116 p168)(includes o116 p193)

(waiting o117)
(includes o117 p5)(includes o117 p82)(includes o117 p87)(includes o117 p106)(includes o117 p127)(includes o117 p146)

(waiting o118)
(includes o118 p78)(includes o118 p81)(includes o118 p91)(includes o118 p102)(includes o118 p109)(includes o118 p122)(includes o118 p139)(includes o118 p194)

(waiting o119)
(includes o119 p34)(includes o119 p76)(includes o119 p115)(includes o119 p140)(includes o119 p142)(includes o119 p148)(includes o119 p157)(includes o119 p171)

(waiting o120)
(includes o120 p5)(includes o120 p19)(includes o120 p84)(includes o120 p107)(includes o120 p109)(includes o120 p122)(includes o120 p144)(includes o120 p145)(includes o120 p164)(includes o120 p167)(includes o120 p171)

(waiting o121)
(includes o121 p65)(includes o121 p72)(includes o121 p110)(includes o121 p152)(includes o121 p156)(includes o121 p215)

(waiting o122)
(includes o122 p18)(includes o122 p81)(includes o122 p184)(includes o122 p223)

(waiting o123)
(includes o123 p34)(includes o123 p81)(includes o123 p110)(includes o123 p126)(includes o123 p143)(includes o123 p189)(includes o123 p191)(includes o123 p205)

(waiting o124)
(includes o124 p11)(includes o124 p33)(includes o124 p45)(includes o124 p127)(includes o124 p132)(includes o124 p150)(includes o124 p169)(includes o124 p182)(includes o124 p187)

(waiting o125)
(includes o125 p6)(includes o125 p58)(includes o125 p87)(includes o125 p92)(includes o125 p108)(includes o125 p119)(includes o125 p130)(includes o125 p137)(includes o125 p171)(includes o125 p202)(includes o125 p289)

(waiting o126)
(includes o126 p36)(includes o126 p65)(includes o126 p122)(includes o126 p134)(includes o126 p166)(includes o126 p170)(includes o126 p250)(includes o126 p261)

(waiting o127)
(includes o127 p47)(includes o127 p48)(includes o127 p72)(includes o127 p101)(includes o127 p112)(includes o127 p118)(includes o127 p128)(includes o127 p218)

(waiting o128)
(includes o128 p77)(includes o128 p79)(includes o128 p87)(includes o128 p110)(includes o128 p124)(includes o128 p145)(includes o128 p179)(includes o128 p193)

(waiting o129)
(includes o129 p112)(includes o129 p113)(includes o129 p146)(includes o129 p206)(includes o129 p212)

(waiting o130)
(includes o130 p29)(includes o130 p41)(includes o130 p89)(includes o130 p100)(includes o130 p123)(includes o130 p145)(includes o130 p279)

(waiting o131)
(includes o131 p16)(includes o131 p56)(includes o131 p84)(includes o131 p85)(includes o131 p93)(includes o131 p104)(includes o131 p109)(includes o131 p112)(includes o131 p146)(includes o131 p168)(includes o131 p212)

(waiting o132)
(includes o132 p60)(includes o132 p81)(includes o132 p114)(includes o132 p120)(includes o132 p171)(includes o132 p181)(includes o132 p192)(includes o132 p205)(includes o132 p279)

(waiting o133)
(includes o133 p100)(includes o133 p110)(includes o133 p121)(includes o133 p138)(includes o133 p169)

(waiting o134)
(includes o134 p4)(includes o134 p50)(includes o134 p58)(includes o134 p61)(includes o134 p81)(includes o134 p105)(includes o134 p144)(includes o134 p176)

(waiting o135)
(includes o135 p67)(includes o135 p72)(includes o135 p186)(includes o135 p190)

(waiting o136)
(includes o136 p82)(includes o136 p95)(includes o136 p97)(includes o136 p119)(includes o136 p162)

(waiting o137)
(includes o137 p36)(includes o137 p73)(includes o137 p81)(includes o137 p103)(includes o137 p124)(includes o137 p130)(includes o137 p135)(includes o137 p186)(includes o137 p209)

(waiting o138)
(includes o138 p8)(includes o138 p37)(includes o138 p43)(includes o138 p92)(includes o138 p105)(includes o138 p128)(includes o138 p149)(includes o138 p155)(includes o138 p157)(includes o138 p171)(includes o138 p209)(includes o138 p270)(includes o138 p290)

(waiting o139)
(includes o139 p47)(includes o139 p114)(includes o139 p132)(includes o139 p175)(includes o139 p185)(includes o139 p189)(includes o139 p197)

(waiting o140)
(includes o140 p55)(includes o140 p69)(includes o140 p121)(includes o140 p123)(includes o140 p157)(includes o140 p178)(includes o140 p187)(includes o140 p196)(includes o140 p239)

(waiting o141)
(includes o141 p74)(includes o141 p103)(includes o141 p116)(includes o141 p117)(includes o141 p135)(includes o141 p141)(includes o141 p152)(includes o141 p165)(includes o141 p182)(includes o141 p189)(includes o141 p204)

(waiting o142)
(includes o142 p72)(includes o142 p75)(includes o142 p88)(includes o142 p100)(includes o142 p128)(includes o142 p156)(includes o142 p172)(includes o142 p208)

(waiting o143)
(includes o143 p97)(includes o143 p105)(includes o143 p107)(includes o143 p110)(includes o143 p120)(includes o143 p143)(includes o143 p149)

(waiting o144)
(includes o144 p68)(includes o144 p95)(includes o144 p99)(includes o144 p118)(includes o144 p168)(includes o144 p187)

(waiting o145)
(includes o145 p11)(includes o145 p105)(includes o145 p107)(includes o145 p115)(includes o145 p128)(includes o145 p133)

(waiting o146)
(includes o146 p45)(includes o146 p79)(includes o146 p101)(includes o146 p140)(includes o146 p149)(includes o146 p175)(includes o146 p200)(includes o146 p201)(includes o146 p204)(includes o146 p234)(includes o146 p249)

(waiting o147)
(includes o147 p2)(includes o147 p59)(includes o147 p63)(includes o147 p65)(includes o147 p99)(includes o147 p113)(includes o147 p114)(includes o147 p128)(includes o147 p133)(includes o147 p138)

(waiting o148)
(includes o148 p77)(includes o148 p144)(includes o148 p183)(includes o148 p190)(includes o148 p220)(includes o148 p228)

(waiting o149)
(includes o149 p65)(includes o149 p93)(includes o149 p114)(includes o149 p144)(includes o149 p161)

(waiting o150)
(includes o150 p21)(includes o150 p65)(includes o150 p138)(includes o150 p156)(includes o150 p174)(includes o150 p189)

(waiting o151)
(includes o151 p2)(includes o151 p64)(includes o151 p76)(includes o151 p117)(includes o151 p118)(includes o151 p166)(includes o151 p167)(includes o151 p170)(includes o151 p172)(includes o151 p185)(includes o151 p203)(includes o151 p223)

(waiting o152)
(includes o152 p23)(includes o152 p51)(includes o152 p70)(includes o152 p138)(includes o152 p139)

(waiting o153)
(includes o153 p25)(includes o153 p55)(includes o153 p105)(includes o153 p147)(includes o153 p199)(includes o153 p200)(includes o153 p221)(includes o153 p225)(includes o153 p228)

(waiting o154)
(includes o154 p6)(includes o154 p16)(includes o154 p83)(includes o154 p102)(includes o154 p150)(includes o154 p162)(includes o154 p177)(includes o154 p178)(includes o154 p184)(includes o154 p241)

(waiting o155)
(includes o155 p46)(includes o155 p109)(includes o155 p114)(includes o155 p134)(includes o155 p145)(includes o155 p153)(includes o155 p160)(includes o155 p167)(includes o155 p170)(includes o155 p205)(includes o155 p214)(includes o155 p225)(includes o155 p281)(includes o155 p294)

(waiting o156)
(includes o156 p83)(includes o156 p121)(includes o156 p131)(includes o156 p135)(includes o156 p158)(includes o156 p170)(includes o156 p177)(includes o156 p221)(includes o156 p222)(includes o156 p237)(includes o156 p254)

(waiting o157)
(includes o157 p36)(includes o157 p88)(includes o157 p114)(includes o157 p117)(includes o157 p143)(includes o157 p153)(includes o157 p157)(includes o157 p198)(includes o157 p205)(includes o157 p225)(includes o157 p228)

(waiting o158)
(includes o158 p16)(includes o158 p99)(includes o158 p107)(includes o158 p145)(includes o158 p153)(includes o158 p183)(includes o158 p200)(includes o158 p209)(includes o158 p216)(includes o158 p222)(includes o158 p255)

(waiting o159)
(includes o159 p12)(includes o159 p13)(includes o159 p98)(includes o159 p135)(includes o159 p156)(includes o159 p179)(includes o159 p199)

(waiting o160)
(includes o160 p74)(includes o160 p81)(includes o160 p91)(includes o160 p141)(includes o160 p178)(includes o160 p182)(includes o160 p185)(includes o160 p255)

(waiting o161)
(includes o161 p136)(includes o161 p140)(includes o161 p147)(includes o161 p165)(includes o161 p185)(includes o161 p187)(includes o161 p192)

(waiting o162)
(includes o162 p66)(includes o162 p118)(includes o162 p136)(includes o162 p152)(includes o162 p170)(includes o162 p194)(includes o162 p196)(includes o162 p204)(includes o162 p213)(includes o162 p228)(includes o162 p253)

(waiting o163)
(includes o163 p58)(includes o163 p113)(includes o163 p115)(includes o163 p148)(includes o163 p205)(includes o163 p223)(includes o163 p274)(includes o163 p282)

(waiting o164)
(includes o164 p18)(includes o164 p62)(includes o164 p102)(includes o164 p135)(includes o164 p142)(includes o164 p156)(includes o164 p173)(includes o164 p179)(includes o164 p195)(includes o164 p202)(includes o164 p230)

(waiting o165)
(includes o165 p104)(includes o165 p115)(includes o165 p120)(includes o165 p169)(includes o165 p180)(includes o165 p181)(includes o165 p198)(includes o165 p252)

(waiting o166)
(includes o166 p128)(includes o166 p135)(includes o166 p165)(includes o166 p170)(includes o166 p194)(includes o166 p204)(includes o166 p225)(includes o166 p247)

(waiting o167)
(includes o167 p15)(includes o167 p73)(includes o167 p99)(includes o167 p125)(includes o167 p158)(includes o167 p164)(includes o167 p170)(includes o167 p173)(includes o167 p187)(includes o167 p192)(includes o167 p202)(includes o167 p264)

(waiting o168)
(includes o168 p169)

(waiting o169)
(includes o169 p11)(includes o169 p26)(includes o169 p115)(includes o169 p120)(includes o169 p155)(includes o169 p164)(includes o169 p179)(includes o169 p181)(includes o169 p189)(includes o169 p198)(includes o169 p199)(includes o169 p202)(includes o169 p236)(includes o169 p245)

(waiting o170)
(includes o170 p95)(includes o170 p96)(includes o170 p131)(includes o170 p152)(includes o170 p157)(includes o170 p165)(includes o170 p210)(includes o170 p217)(includes o170 p221)(includes o170 p233)(includes o170 p253)

(waiting o171)
(includes o171 p101)(includes o171 p107)(includes o171 p163)(includes o171 p165)(includes o171 p168)(includes o171 p174)(includes o171 p180)(includes o171 p182)(includes o171 p211)

(waiting o172)
(includes o172 p32)(includes o172 p53)(includes o172 p151)(includes o172 p201)(includes o172 p214)

(waiting o173)
(includes o173 p50)(includes o173 p102)(includes o173 p117)(includes o173 p152)(includes o173 p161)(includes o173 p175)(includes o173 p183)(includes o173 p199)(includes o173 p205)(includes o173 p219)(includes o173 p232)(includes o173 p241)(includes o173 p265)

(waiting o174)
(includes o174 p3)(includes o174 p35)(includes o174 p101)(includes o174 p106)(includes o174 p132)(includes o174 p137)(includes o174 p189)(includes o174 p203)(includes o174 p204)(includes o174 p293)

(waiting o175)
(includes o175 p94)(includes o175 p115)(includes o175 p120)(includes o175 p142)(includes o175 p156)(includes o175 p194)(includes o175 p198)(includes o175 p224)(includes o175 p240)(includes o175 p241)(includes o175 p257)

(waiting o176)
(includes o176 p32)(includes o176 p113)(includes o176 p137)(includes o176 p179)(includes o176 p180)(includes o176 p184)(includes o176 p185)(includes o176 p198)(includes o176 p202)(includes o176 p231)

(waiting o177)
(includes o177 p11)(includes o177 p104)(includes o177 p124)(includes o177 p125)(includes o177 p184)(includes o177 p199)(includes o177 p214)(includes o177 p216)

(waiting o178)
(includes o178 p13)(includes o178 p83)(includes o178 p103)(includes o178 p105)(includes o178 p143)(includes o178 p147)(includes o178 p173)(includes o178 p183)(includes o178 p204)(includes o178 p247)(includes o178 p280)

(waiting o179)
(includes o179 p127)(includes o179 p144)(includes o179 p149)(includes o179 p162)(includes o179 p167)(includes o179 p169)(includes o179 p204)(includes o179 p210)(includes o179 p230)(includes o179 p235)(includes o179 p248)

(waiting o180)
(includes o180 p94)(includes o180 p116)(includes o180 p136)(includes o180 p165)(includes o180 p167)(includes o180 p192)(includes o180 p210)(includes o180 p216)(includes o180 p223)(includes o180 p289)

(waiting o181)
(includes o181 p11)(includes o181 p43)(includes o181 p168)(includes o181 p174)(includes o181 p229)(includes o181 p240)(includes o181 p256)(includes o181 p271)

(waiting o182)
(includes o182 p16)(includes o182 p30)(includes o182 p133)(includes o182 p137)(includes o182 p142)(includes o182 p151)(includes o182 p190)(includes o182 p204)(includes o182 p225)

(waiting o183)
(includes o183 p154)(includes o183 p167)(includes o183 p256)

(waiting o184)
(includes o184 p99)(includes o184 p112)(includes o184 p121)(includes o184 p142)(includes o184 p159)(includes o184 p161)(includes o184 p179)(includes o184 p196)(includes o184 p220)(includes o184 p269)

(waiting o185)
(includes o185 p86)(includes o185 p111)(includes o185 p112)(includes o185 p159)

(waiting o186)
(includes o186 p18)(includes o186 p67)(includes o186 p88)(includes o186 p127)(includes o186 p133)(includes o186 p149)(includes o186 p174)(includes o186 p188)(includes o186 p194)(includes o186 p203)(includes o186 p216)(includes o186 p234)(includes o186 p257)

(waiting o187)
(includes o187 p11)(includes o187 p112)(includes o187 p129)(includes o187 p160)(includes o187 p174)(includes o187 p194)(includes o187 p211)(includes o187 p245)

(waiting o188)
(includes o188 p152)(includes o188 p174)(includes o188 p207)(includes o188 p231)(includes o188 p266)

(waiting o189)
(includes o189 p61)(includes o189 p68)(includes o189 p122)(includes o189 p131)(includes o189 p150)(includes o189 p153)(includes o189 p156)(includes o189 p172)(includes o189 p180)(includes o189 p193)(includes o189 p210)(includes o189 p251)(includes o189 p265)

(waiting o190)
(includes o190 p152)(includes o190 p176)(includes o190 p189)(includes o190 p191)(includes o190 p202)(includes o190 p216)(includes o190 p239)(includes o190 p260)(includes o190 p286)

(waiting o191)
(includes o191 p29)(includes o191 p53)(includes o191 p62)(includes o191 p106)(includes o191 p111)(includes o191 p139)(includes o191 p146)(includes o191 p167)(includes o191 p169)(includes o191 p187)(includes o191 p192)(includes o191 p210)(includes o191 p223)(includes o191 p237)(includes o191 p245)(includes o191 p259)(includes o191 p261)

(waiting o192)
(includes o192 p84)(includes o192 p115)(includes o192 p158)(includes o192 p182)(includes o192 p183)(includes o192 p230)(includes o192 p231)

(waiting o193)
(includes o193 p18)(includes o193 p67)(includes o193 p186)(includes o193 p194)(includes o193 p227)(includes o193 p267)(includes o193 p282)

(waiting o194)
(includes o194 p139)(includes o194 p147)(includes o194 p180)(includes o194 p204)(includes o194 p216)(includes o194 p239)

(waiting o195)
(includes o195 p80)(includes o195 p195)(includes o195 p213)(includes o195 p220)(includes o195 p224)(includes o195 p231)(includes o195 p250)

(waiting o196)
(includes o196 p15)(includes o196 p20)(includes o196 p33)(includes o196 p75)(includes o196 p112)(includes o196 p158)(includes o196 p167)(includes o196 p175)(includes o196 p259)(includes o196 p260)(includes o196 p284)

(waiting o197)
(includes o197 p39)(includes o197 p119)(includes o197 p132)(includes o197 p160)(includes o197 p167)(includes o197 p195)(includes o197 p206)(includes o197 p217)(includes o197 p220)(includes o197 p262)(includes o197 p266)(includes o197 p272)

(waiting o198)
(includes o198 p47)(includes o198 p95)(includes o198 p164)(includes o198 p167)(includes o198 p174)(includes o198 p182)(includes o198 p209)(includes o198 p253)

(waiting o199)
(includes o199 p77)(includes o199 p145)(includes o199 p146)(includes o199 p150)(includes o199 p171)(includes o199 p187)(includes o199 p190)(includes o199 p198)(includes o199 p232)(includes o199 p262)

(waiting o200)
(includes o200 p136)(includes o200 p138)(includes o200 p150)(includes o200 p175)(includes o200 p195)(includes o200 p203)(includes o200 p249)(includes o200 p262)

(waiting o201)
(includes o201 p126)(includes o201 p219)(includes o201 p241)(includes o201 p260)

(waiting o202)
(includes o202 p27)(includes o202 p32)(includes o202 p163)(includes o202 p179)(includes o202 p183)(includes o202 p206)(includes o202 p210)(includes o202 p216)(includes o202 p228)(includes o202 p238)(includes o202 p242)(includes o202 p243)

(waiting o203)
(includes o203 p24)(includes o203 p48)(includes o203 p136)(includes o203 p167)(includes o203 p171)(includes o203 p177)(includes o203 p196)(includes o203 p228)(includes o203 p237)(includes o203 p247)(includes o203 p261)

(waiting o204)
(includes o204 p63)(includes o204 p141)(includes o204 p163)(includes o204 p181)(includes o204 p209)(includes o204 p211)(includes o204 p231)(includes o204 p238)(includes o204 p253)

(waiting o205)
(includes o205 p71)(includes o205 p148)(includes o205 p168)(includes o205 p170)(includes o205 p184)(includes o205 p196)(includes o205 p216)(includes o205 p227)(includes o205 p241)(includes o205 p258)(includes o205 p272)(includes o205 p290)

(waiting o206)
(includes o206 p126)(includes o206 p169)(includes o206 p189)(includes o206 p214)(includes o206 p225)(includes o206 p226)(includes o206 p240)(includes o206 p244)(includes o206 p270)

(waiting o207)
(includes o207 p121)(includes o207 p123)(includes o207 p126)(includes o207 p145)(includes o207 p163)(includes o207 p167)(includes o207 p184)

(waiting o208)
(includes o208 p59)(includes o208 p76)(includes o208 p112)(includes o208 p144)(includes o208 p173)(includes o208 p185)(includes o208 p191)(includes o208 p201)(includes o208 p227)(includes o208 p230)(includes o208 p232)(includes o208 p249)(includes o208 p262)

(waiting o209)
(includes o209 p33)(includes o209 p36)(includes o209 p67)(includes o209 p179)(includes o209 p191)(includes o209 p195)(includes o209 p217)(includes o209 p233)(includes o209 p254)(includes o209 p259)(includes o209 p268)

(waiting o210)
(includes o210 p9)(includes o210 p188)(includes o210 p201)(includes o210 p221)(includes o210 p227)(includes o210 p245)(includes o210 p247)(includes o210 p250)(includes o210 p252)(includes o210 p282)

(waiting o211)
(includes o211 p51)(includes o211 p161)(includes o211 p172)(includes o211 p184)(includes o211 p225)(includes o211 p240)(includes o211 p255)(includes o211 p262)(includes o211 p270)

(waiting o212)
(includes o212 p87)(includes o212 p111)(includes o212 p182)(includes o212 p212)(includes o212 p280)(includes o212 p293)

(waiting o213)
(includes o213 p20)(includes o213 p78)(includes o213 p100)(includes o213 p166)(includes o213 p179)(includes o213 p180)(includes o213 p184)(includes o213 p201)(includes o213 p202)(includes o213 p219)(includes o213 p227)(includes o213 p241)(includes o213 p259)(includes o213 p269)(includes o213 p277)

(waiting o214)
(includes o214 p171)(includes o214 p175)(includes o214 p188)(includes o214 p198)(includes o214 p219)(includes o214 p227)(includes o214 p229)(includes o214 p270)(includes o214 p285)

(waiting o215)
(includes o215 p48)(includes o215 p64)(includes o215 p146)(includes o215 p167)(includes o215 p183)(includes o215 p193)(includes o215 p217)(includes o215 p236)(includes o215 p239)(includes o215 p240)(includes o215 p244)(includes o215 p250)(includes o215 p280)

(waiting o216)
(includes o216 p16)(includes o216 p62)(includes o216 p129)(includes o216 p131)(includes o216 p180)(includes o216 p186)(includes o216 p208)(includes o216 p225)(includes o216 p239)(includes o216 p259)

(waiting o217)
(includes o217 p159)(includes o217 p170)(includes o217 p207)(includes o217 p212)(includes o217 p224)(includes o217 p240)(includes o217 p250)

(waiting o218)
(includes o218 p13)(includes o218 p85)(includes o218 p127)(includes o218 p154)(includes o218 p217)(includes o218 p227)(includes o218 p237)(includes o218 p249)(includes o218 p275)(includes o218 p278)

(waiting o219)
(includes o219 p111)(includes o219 p163)(includes o219 p173)(includes o219 p178)(includes o219 p217)(includes o219 p246)(includes o219 p294)

(waiting o220)
(includes o220 p14)(includes o220 p18)(includes o220 p197)(includes o220 p228)

(waiting o221)
(includes o221 p10)(includes o221 p69)(includes o221 p179)(includes o221 p198)(includes o221 p208)(includes o221 p224)(includes o221 p228)(includes o221 p241)(includes o221 p242)(includes o221 p250)(includes o221 p253)(includes o221 p257)(includes o221 p284)

(waiting o222)
(includes o222 p135)(includes o222 p164)(includes o222 p190)(includes o222 p211)(includes o222 p218)(includes o222 p222)(includes o222 p228)(includes o222 p234)(includes o222 p266)(includes o222 p287)

(waiting o223)
(includes o223 p100)(includes o223 p161)(includes o223 p184)(includes o223 p201)(includes o223 p224)(includes o223 p227)(includes o223 p238)(includes o223 p245)(includes o223 p262)

(waiting o224)
(includes o224 p18)(includes o224 p26)(includes o224 p114)(includes o224 p143)(includes o224 p160)(includes o224 p173)(includes o224 p185)(includes o224 p215)(includes o224 p229)(includes o224 p244)(includes o224 p277)

(waiting o225)
(includes o225 p50)(includes o225 p71)(includes o225 p178)(includes o225 p224)(includes o225 p229)(includes o225 p237)(includes o225 p280)

(waiting o226)
(includes o226 p72)(includes o226 p140)(includes o226 p143)(includes o226 p195)(includes o226 p207)(includes o226 p208)(includes o226 p209)(includes o226 p228)(includes o226 p267)(includes o226 p283)

(waiting o227)
(includes o227 p30)(includes o227 p45)(includes o227 p97)(includes o227 p179)(includes o227 p189)(includes o227 p209)(includes o227 p223)(includes o227 p235)(includes o227 p240)(includes o227 p246)

(waiting o228)
(includes o228 p14)(includes o228 p44)(includes o228 p216)(includes o228 p259)(includes o228 p279)(includes o228 p280)(includes o228 p284)

(waiting o229)
(includes o229 p115)(includes o229 p166)(includes o229 p180)(includes o229 p183)(includes o229 p193)(includes o229 p200)(includes o229 p203)(includes o229 p206)(includes o229 p232)(includes o229 p235)(includes o229 p246)(includes o229 p257)(includes o229 p268)(includes o229 p283)

(waiting o230)
(includes o230 p7)(includes o230 p75)(includes o230 p141)(includes o230 p169)(includes o230 p185)(includes o230 p207)(includes o230 p294)

(waiting o231)
(includes o231 p119)(includes o231 p152)(includes o231 p186)(includes o231 p194)(includes o231 p196)(includes o231 p253)(includes o231 p267)

(waiting o232)
(includes o232 p67)(includes o232 p174)(includes o232 p209)(includes o232 p217)(includes o232 p254)

(waiting o233)
(includes o233 p148)(includes o233 p203)(includes o233 p217)(includes o233 p255)(includes o233 p271)

(waiting o234)
(includes o234 p20)(includes o234 p66)(includes o234 p231)(includes o234 p237)(includes o234 p273)(includes o234 p283)(includes o234 p285)(includes o234 p289)

(waiting o235)
(includes o235 p35)(includes o235 p159)(includes o235 p163)(includes o235 p201)(includes o235 p208)(includes o235 p228)(includes o235 p240)(includes o235 p250)(includes o235 p266)(includes o235 p268)(includes o235 p285)

(waiting o236)
(includes o236 p126)(includes o236 p151)(includes o236 p185)(includes o236 p190)(includes o236 p196)(includes o236 p197)(includes o236 p210)(includes o236 p223)(includes o236 p240)(includes o236 p256)(includes o236 p259)(includes o236 p278)

(waiting o237)
(includes o237 p107)(includes o237 p139)(includes o237 p200)(includes o237 p248)(includes o237 p264)

(waiting o238)
(includes o238 p68)(includes o238 p100)(includes o238 p121)(includes o238 p177)(includes o238 p196)(includes o238 p204)(includes o238 p224)(includes o238 p227)(includes o238 p229)(includes o238 p232)(includes o238 p242)(includes o238 p243)(includes o238 p246)(includes o238 p256)(includes o238 p289)

(waiting o239)
(includes o239 p175)(includes o239 p179)(includes o239 p181)(includes o239 p183)(includes o239 p212)(includes o239 p261)(includes o239 p280)(includes o239 p288)

(waiting o240)
(includes o240 p95)(includes o240 p197)(includes o240 p210)(includes o240 p241)(includes o240 p250)(includes o240 p257)(includes o240 p266)(includes o240 p267)

(waiting o241)
(includes o241 p192)(includes o241 p213)(includes o241 p226)(includes o241 p230)(includes o241 p240)(includes o241 p253)(includes o241 p254)

(waiting o242)
(includes o242 p128)(includes o242 p151)(includes o242 p186)(includes o242 p196)(includes o242 p217)(includes o242 p220)(includes o242 p226)(includes o242 p227)(includes o242 p230)(includes o242 p234)(includes o242 p262)(includes o242 p279)(includes o242 p285)

(waiting o243)
(includes o243 p27)(includes o243 p226)(includes o243 p227)(includes o243 p229)(includes o243 p235)(includes o243 p246)(includes o243 p266)(includes o243 p283)(includes o243 p284)

(waiting o244)
(includes o244 p2)(includes o244 p93)(includes o244 p128)(includes o244 p141)(includes o244 p144)(includes o244 p145)(includes o244 p173)(includes o244 p182)(includes o244 p197)(includes o244 p257)(includes o244 p285)

(waiting o245)
(includes o245 p223)(includes o245 p235)(includes o245 p280)(includes o245 p285)

(waiting o246)
(includes o246 p50)(includes o246 p195)(includes o246 p251)(includes o246 p255)(includes o246 p264)(includes o246 p270)(includes o246 p273)(includes o246 p286)

(waiting o247)
(includes o247 p104)(includes o247 p115)(includes o247 p196)(includes o247 p237)(includes o247 p244)(includes o247 p257)(includes o247 p265)

(waiting o248)
(includes o248 p165)(includes o248 p171)(includes o248 p172)(includes o248 p196)(includes o248 p276)(includes o248 p277)(includes o248 p278)(includes o248 p285)

(waiting o249)
(includes o249 p79)(includes o249 p173)(includes o249 p201)(includes o249 p206)(includes o249 p215)(includes o249 p216)(includes o249 p219)(includes o249 p251)(includes o249 p264)(includes o249 p265)(includes o249 p284)

(waiting o250)
(includes o250 p26)(includes o250 p151)(includes o250 p196)(includes o250 p216)(includes o250 p218)(includes o250 p229)(includes o250 p237)(includes o250 p275)(includes o250 p286)

(waiting o251)
(includes o251 p124)(includes o251 p217)(includes o251 p250)(includes o251 p276)(includes o251 p291)

(waiting o252)
(includes o252 p25)(includes o252 p122)(includes o252 p208)(includes o252 p209)(includes o252 p212)(includes o252 p226)(includes o252 p261)(includes o252 p273)

(waiting o253)
(includes o253 p70)(includes o253 p104)(includes o253 p186)(includes o253 p216)(includes o253 p225)

(waiting o254)
(includes o254 p53)(includes o254 p130)(includes o254 p244)(includes o254 p275)

(waiting o255)
(includes o255 p49)(includes o255 p75)(includes o255 p226)(includes o255 p233)(includes o255 p238)(includes o255 p250)(includes o255 p265)(includes o255 p270)(includes o255 p274)

(waiting o256)
(includes o256 p1)(includes o256 p191)(includes o256 p209)(includes o256 p232)(includes o256 p239)(includes o256 p269)(includes o256 p271)(includes o256 p272)

(waiting o257)
(includes o257 p92)(includes o257 p112)(includes o257 p211)(includes o257 p247)

(waiting o258)
(includes o258 p187)(includes o258 p190)(includes o258 p225)(includes o258 p233)(includes o258 p238)(includes o258 p257)

(waiting o259)
(includes o259 p211)(includes o259 p245)(includes o259 p261)

(waiting o260)
(includes o260 p167)(includes o260 p171)(includes o260 p213)(includes o260 p220)(includes o260 p226)(includes o260 p230)(includes o260 p235)(includes o260 p240)(includes o260 p257)(includes o260 p274)

(waiting o261)
(includes o261 p134)(includes o261 p163)(includes o261 p183)(includes o261 p192)(includes o261 p221)(includes o261 p231)(includes o261 p247)(includes o261 p256)(includes o261 p273)(includes o261 p284)

(waiting o262)
(includes o262 p60)(includes o262 p64)(includes o262 p88)(includes o262 p179)(includes o262 p186)(includes o262 p196)(includes o262 p204)(includes o262 p260)

(waiting o263)
(includes o263 p182)(includes o263 p211)(includes o263 p249)(includes o263 p262)(includes o263 p263)(includes o263 p277)

(waiting o264)
(includes o264 p65)(includes o264 p216)(includes o264 p243)(includes o264 p256)

(waiting o265)
(includes o265 p56)(includes o265 p71)(includes o265 p169)(includes o265 p187)(includes o265 p216)(includes o265 p236)(includes o265 p280)

(waiting o266)
(includes o266 p195)(includes o266 p205)(includes o266 p206)(includes o266 p214)(includes o266 p241)(includes o266 p253)(includes o266 p255)(includes o266 p268)(includes o266 p289)

(waiting o267)
(includes o267 p2)(includes o267 p146)(includes o267 p197)(includes o267 p229)(includes o267 p230)(includes o267 p243)(includes o267 p252)(includes o267 p253)(includes o267 p258)(includes o267 p284)

(waiting o268)
(includes o268 p121)(includes o268 p187)(includes o268 p212)(includes o268 p213)(includes o268 p261)(includes o268 p271)(includes o268 p280)

(waiting o269)
(includes o269 p84)(includes o269 p236)(includes o269 p238)(includes o269 p251)(includes o269 p257)(includes o269 p264)(includes o269 p267)

(waiting o270)
(includes o270 p75)(includes o270 p142)(includes o270 p144)(includes o270 p190)(includes o270 p232)(includes o270 p269)

(waiting o271)
(includes o271 p205)(includes o271 p222)(includes o271 p230)(includes o271 p236)(includes o271 p237)(includes o271 p263)(includes o271 p284)(includes o271 p292)(includes o271 p293)

(waiting o272)
(includes o272 p147)(includes o272 p178)(includes o272 p205)(includes o272 p242)(includes o272 p270)(includes o272 p280)(includes o272 p282)(includes o272 p285)

(waiting o273)
(includes o273 p65)(includes o273 p232)(includes o273 p257)(includes o273 p292)

(waiting o274)
(includes o274 p12)(includes o274 p83)(includes o274 p84)(includes o274 p98)(includes o274 p112)(includes o274 p133)(includes o274 p195)(includes o274 p217)(includes o274 p229)(includes o274 p235)(includes o274 p250)(includes o274 p252)(includes o274 p262)(includes o274 p293)

(waiting o275)
(includes o275 p168)(includes o275 p187)(includes o275 p251)(includes o275 p259)

(waiting o276)
(includes o276 p2)(includes o276 p108)(includes o276 p204)(includes o276 p248)(includes o276 p275)(includes o276 p282)(includes o276 p287)

(waiting o277)
(includes o277 p129)(includes o277 p202)(includes o277 p206)(includes o277 p246)(includes o277 p254)(includes o277 p269)(includes o277 p291)

(waiting o278)
(includes o278 p11)(includes o278 p169)(includes o278 p185)(includes o278 p202)(includes o278 p208)(includes o278 p256)(includes o278 p262)(includes o278 p267)(includes o278 p281)

(waiting o279)
(includes o279 p50)(includes o279 p136)(includes o279 p178)(includes o279 p197)(includes o279 p282)

(waiting o280)
(includes o280 p79)(includes o280 p83)(includes o280 p109)(includes o280 p154)(includes o280 p233)(includes o280 p240)(includes o280 p244)(includes o280 p250)(includes o280 p260)(includes o280 p277)(includes o280 p288)

(waiting o281)
(includes o281 p38)(includes o281 p208)(includes o281 p256)(includes o281 p260)(includes o281 p261)(includes o281 p271)

(waiting o282)
(includes o282 p80)(includes o282 p150)(includes o282 p204)(includes o282 p249)(includes o282 p251)(includes o282 p279)

(waiting o283)
(includes o283 p18)(includes o283 p70)(includes o283 p163)(includes o283 p181)(includes o283 p234)(includes o283 p239)(includes o283 p249)(includes o283 p254)(includes o283 p277)(includes o283 p279)(includes o283 p287)(includes o283 p288)

(waiting o284)
(includes o284 p118)(includes o284 p229)(includes o284 p273)(includes o284 p279)(includes o284 p294)

(waiting o285)
(includes o285 p155)(includes o285 p232)(includes o285 p234)(includes o285 p237)(includes o285 p247)(includes o285 p268)

(waiting o286)
(includes o286 p1)(includes o286 p33)(includes o286 p78)(includes o286 p131)(includes o286 p183)(includes o286 p201)(includes o286 p235)(includes o286 p261)(includes o286 p262)(includes o286 p280)(includes o286 p282)

(waiting o287)
(includes o287 p10)(includes o287 p210)(includes o287 p238)(includes o287 p249)(includes o287 p291)(includes o287 p294)

(waiting o288)
(includes o288 p129)(includes o288 p133)(includes o288 p223)(includes o288 p274)(includes o288 p290)

(waiting o289)
(includes o289 p85)(includes o289 p91)(includes o289 p108)(includes o289 p133)(includes o289 p257)(includes o289 p265)(includes o289 p270)(includes o289 p272)(includes o289 p273)

(waiting o290)
(includes o290 p233)(includes o290 p237)(includes o290 p264)

(waiting o291)
(includes o291 p96)(includes o291 p183)(includes o291 p214)(includes o291 p277)

(waiting o292)
(includes o292 p165)(includes o292 p223)(includes o292 p252)(includes o292 p257)(includes o292 p262)(includes o292 p274)(includes o292 p285)(includes o292 p292)

(waiting o293)
(includes o293 p42)(includes o293 p222)(includes o293 p239)(includes o293 p248)(includes o293 p274)

(waiting o294)
(includes o294 p25)(includes o294 p148)(includes o294 p205)(includes o294 p270)(includes o294 p281)(includes o294 p282)(includes o294 p283)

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
))
(:metric minimize (total-cost))

)

