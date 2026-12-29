(define (problem os)
(:domain openstacks-sequencedstrips-nonADL)
(:objects
n0 n1 n2 n3 n4 n5 n6 n7 n8 n9 n10 n11 n12 n13 n14 n15 n16 n17 n18 n19 n20 n21 n22 n23 n24 n25 n26 n27 n28 n29 n30 n31 n32 n33 n34 n35 n36 n37 n38 n39 n40 n41 n42 n43 n44 n45 n46 n47 n48 n49 n50 n51 n52 n53 n54 n55 n56 n57 n58 n59 n60 n61 n62 n63 n64 n65 n66 n67 n68 n69 n70 n71 n72 n73 n74 n75 n76 n77 n78 n79 n80 n81 n82 n83 n84 n85 n86 n87 n88 n89 n90 n91 n92 n93 n94 n95 n96 n97 n98 n99 n100 n101 n102 n103 n104 n105 n106 n107 n108 n109 n110 n111 n112 n113 n114 n115 n116 n117 n118 n119 n120 n121 n122 n123 n124 n125 n126 n127 n128 n129 n130 n131 n132 n133 n134 n135 n136 n137 n138 n139 n140 n141 n142 n143 n144 n145 n146 n147 n148 n149 n150 n151 n152 n153 n154 n155 n156 n157 n158 n159 n160 n161 n162 n163 n164 n165 n166 n167 n168 n169 n170 n171 n172 n173 n174 n175 n176 n177 n178 n179 n180 n181 n182 n183 n184 n185 n186 n187 n188 n189 n190 n191 n192 n193 n194 n195 n196 n197 n198 n199 n200 n201 n202 n203 n204 n205 n206 n207 n208 n209 n210 n211 n212 n213 n214 n215 n216 n217 n218 n219 n220 n221 n222 n223 n224 n225 n226 n227 n228 n229 n230 n231 n232 n233 n234 n235 n236 n237 n238 n239 n240 n241 n242 n243 n244 n245 n246 n247 n248 n249 n250 n251 n252 n253 n254 n255 n256 n257  - count
)

(:init
(next-count n0 n1) (next-count n1 n2) (next-count n2 n3) (next-count n3 n4) (next-count n4 n5) (next-count n5 n6) (next-count n6 n7) (next-count n7 n8) (next-count n8 n9) (next-count n9 n10) (next-count n10 n11) (next-count n11 n12) (next-count n12 n13) (next-count n13 n14) (next-count n14 n15) (next-count n15 n16) (next-count n16 n17) (next-count n17 n18) (next-count n18 n19) (next-count n19 n20) (next-count n20 n21) (next-count n21 n22) (next-count n22 n23) (next-count n23 n24) (next-count n24 n25) (next-count n25 n26) (next-count n26 n27) (next-count n27 n28) (next-count n28 n29) (next-count n29 n30) (next-count n30 n31) (next-count n31 n32) (next-count n32 n33) (next-count n33 n34) (next-count n34 n35) (next-count n35 n36) (next-count n36 n37) (next-count n37 n38) (next-count n38 n39) (next-count n39 n40) (next-count n40 n41) (next-count n41 n42) (next-count n42 n43) (next-count n43 n44) (next-count n44 n45) (next-count n45 n46) (next-count n46 n47) (next-count n47 n48) (next-count n48 n49) (next-count n49 n50) (next-count n50 n51) (next-count n51 n52) (next-count n52 n53) (next-count n53 n54) (next-count n54 n55) (next-count n55 n56) (next-count n56 n57) (next-count n57 n58) (next-count n58 n59) (next-count n59 n60) (next-count n60 n61) (next-count n61 n62) (next-count n62 n63) (next-count n63 n64) (next-count n64 n65) (next-count n65 n66) (next-count n66 n67) (next-count n67 n68) (next-count n68 n69) (next-count n69 n70) (next-count n70 n71) (next-count n71 n72) (next-count n72 n73) (next-count n73 n74) (next-count n74 n75) (next-count n75 n76) (next-count n76 n77) (next-count n77 n78) (next-count n78 n79) (next-count n79 n80) (next-count n80 n81) (next-count n81 n82) (next-count n82 n83) (next-count n83 n84) (next-count n84 n85) (next-count n85 n86) (next-count n86 n87) (next-count n87 n88) (next-count n88 n89) (next-count n89 n90) (next-count n90 n91) (next-count n91 n92) (next-count n92 n93) (next-count n93 n94) (next-count n94 n95) (next-count n95 n96) (next-count n96 n97) (next-count n97 n98) (next-count n98 n99) (next-count n99 n100) (next-count n100 n101) (next-count n101 n102) (next-count n102 n103) (next-count n103 n104) (next-count n104 n105) (next-count n105 n106) (next-count n106 n107) (next-count n107 n108) (next-count n108 n109) (next-count n109 n110) (next-count n110 n111) (next-count n111 n112) (next-count n112 n113) (next-count n113 n114) (next-count n114 n115) (next-count n115 n116) (next-count n116 n117) (next-count n117 n118) (next-count n118 n119) (next-count n119 n120) (next-count n120 n121) (next-count n121 n122) (next-count n122 n123) (next-count n123 n124) (next-count n124 n125) (next-count n125 n126) (next-count n126 n127) (next-count n127 n128) (next-count n128 n129) (next-count n129 n130) (next-count n130 n131) (next-count n131 n132) (next-count n132 n133) (next-count n133 n134) (next-count n134 n135) (next-count n135 n136) (next-count n136 n137) (next-count n137 n138) (next-count n138 n139) (next-count n139 n140) (next-count n140 n141) (next-count n141 n142) (next-count n142 n143) (next-count n143 n144) (next-count n144 n145) (next-count n145 n146) (next-count n146 n147) (next-count n147 n148) (next-count n148 n149) (next-count n149 n150) (next-count n150 n151) (next-count n151 n152) (next-count n152 n153) (next-count n153 n154) (next-count n154 n155) (next-count n155 n156) (next-count n156 n157) (next-count n157 n158) (next-count n158 n159) (next-count n159 n160) (next-count n160 n161) (next-count n161 n162) (next-count n162 n163) (next-count n163 n164) (next-count n164 n165) (next-count n165 n166) (next-count n166 n167) (next-count n167 n168) (next-count n168 n169) (next-count n169 n170) (next-count n170 n171) (next-count n171 n172) (next-count n172 n173) (next-count n173 n174) (next-count n174 n175) (next-count n175 n176) (next-count n176 n177) (next-count n177 n178) (next-count n178 n179) (next-count n179 n180) (next-count n180 n181) (next-count n181 n182) (next-count n182 n183) (next-count n183 n184) (next-count n184 n185) (next-count n185 n186) (next-count n186 n187) (next-count n187 n188) (next-count n188 n189) (next-count n189 n190) (next-count n190 n191) (next-count n191 n192) (next-count n192 n193) (next-count n193 n194) (next-count n194 n195) (next-count n195 n196) (next-count n196 n197) (next-count n197 n198) (next-count n198 n199) (next-count n199 n200) (next-count n200 n201) (next-count n201 n202) (next-count n202 n203) (next-count n203 n204) (next-count n204 n205) (next-count n205 n206) (next-count n206 n207) (next-count n207 n208) (next-count n208 n209) (next-count n209 n210) (next-count n210 n211) (next-count n211 n212) (next-count n212 n213) (next-count n213 n214) (next-count n214 n215) (next-count n215 n216) (next-count n216 n217) (next-count n217 n218) (next-count n218 n219) (next-count n219 n220) (next-count n220 n221) (next-count n221 n222) (next-count n222 n223) (next-count n223 n224) (next-count n224 n225) (next-count n225 n226) (next-count n226 n227) (next-count n227 n228) (next-count n228 n229) (next-count n229 n230) (next-count n230 n231) (next-count n231 n232) (next-count n232 n233) (next-count n233 n234) (next-count n234 n235) (next-count n235 n236) (next-count n236 n237) (next-count n237 n238) (next-count n238 n239) (next-count n239 n240) (next-count n240 n241) (next-count n241 n242) (next-count n242 n243) (next-count n243 n244) (next-count n244 n245) (next-count n245 n246) (next-count n246 n247) (next-count n247 n248) (next-count n248 n249) (next-count n249 n250) (next-count n250 n251) (next-count n251 n252) (next-count n252 n253) (next-count n253 n254) (next-count n254 n255) (next-count n255 n256) (next-count n256 n257) 
(stacks-avail n0)

(waiting o1)
(includes o1 p7)(includes o1 p15)(includes o1 p28)(includes o1 p175)(includes o1 p225)(includes o1 p251)

(waiting o2)
(includes o2 p253)

(waiting o3)
(includes o3 p20)(includes o3 p28)(includes o3 p41)(includes o3 p103)(includes o3 p120)

(waiting o4)
(includes o4 p12)(includes o4 p17)(includes o4 p178)

(waiting o5)
(includes o5 p12)(includes o5 p14)(includes o5 p39)(includes o5 p43)(includes o5 p55)(includes o5 p94)(includes o5 p101)(includes o5 p113)

(waiting o6)
(includes o6 p19)(includes o6 p20)(includes o6 p23)(includes o6 p41)(includes o6 p95)(includes o6 p165)(includes o6 p191)

(waiting o7)
(includes o7 p7)(includes o7 p19)(includes o7 p25)(includes o7 p34)(includes o7 p52)(includes o7 p104)(includes o7 p131)(includes o7 p253)

(waiting o8)
(includes o8 p16)(includes o8 p27)(includes o8 p48)

(waiting o9)
(includes o9 p42)(includes o9 p49)(includes o9 p133)(includes o9 p153)(includes o9 p167)

(waiting o10)
(includes o10 p14)(includes o10 p43)(includes o10 p67)(includes o10 p158)(includes o10 p180)(includes o10 p228)(includes o10 p240)

(waiting o11)
(includes o11 p6)(includes o11 p13)(includes o11 p20)(includes o11 p44)(includes o11 p245)

(waiting o12)
(includes o12 p1)(includes o12 p22)(includes o12 p48)(includes o12 p71)(includes o12 p74)(includes o12 p195)

(waiting o13)
(includes o13 p2)(includes o13 p14)(includes o13 p22)(includes o13 p40)(includes o13 p95)(includes o13 p174)

(waiting o14)
(includes o14 p43)(includes o14 p44)(includes o14 p101)(includes o14 p138)(includes o14 p201)(includes o14 p255)

(waiting o15)
(includes o15 p1)(includes o15 p12)(includes o15 p22)(includes o15 p31)(includes o15 p36)(includes o15 p40)(includes o15 p53)(includes o15 p56)(includes o15 p152)(includes o15 p202)(includes o15 p221)

(waiting o16)
(includes o16 p4)(includes o16 p7)(includes o16 p15)(includes o16 p20)(includes o16 p22)(includes o16 p31)(includes o16 p36)(includes o16 p84)(includes o16 p109)(includes o16 p130)(includes o16 p218)(includes o16 p227)

(waiting o17)
(includes o17 p12)(includes o17 p15)(includes o17 p26)(includes o17 p36)(includes o17 p46)(includes o17 p64)(includes o17 p82)(includes o17 p138)(includes o17 p207)

(waiting o18)
(includes o18 p3)(includes o18 p8)(includes o18 p19)(includes o18 p39)(includes o18 p63)(includes o18 p98)(includes o18 p131)(includes o18 p194)(includes o18 p246)

(waiting o19)
(includes o19 p10)(includes o19 p46)(includes o19 p54)(includes o19 p93)(includes o19 p96)(includes o19 p98)(includes o19 p223)(includes o19 p232)

(waiting o20)
(includes o20 p8)(includes o20 p21)(includes o20 p43)(includes o20 p68)(includes o20 p77)(includes o20 p85)(includes o20 p153)

(waiting o21)
(includes o21 p31)(includes o21 p35)(includes o21 p63)(includes o21 p94)

(waiting o22)
(includes o22 p25)(includes o22 p32)(includes o22 p78)(includes o22 p180)(includes o22 p201)(includes o22 p215)

(waiting o23)
(includes o23 p5)(includes o23 p22)(includes o23 p56)(includes o23 p64)(includes o23 p93)

(waiting o24)
(includes o24 p12)(includes o24 p33)(includes o24 p47)(includes o24 p48)(includes o24 p49)(includes o24 p58)(includes o24 p189)

(waiting o25)
(includes o25 p12)(includes o25 p16)(includes o25 p35)(includes o25 p44)(includes o25 p46)(includes o25 p49)(includes o25 p58)(includes o25 p67)(includes o25 p83)(includes o25 p129)(includes o25 p217)

(waiting o26)
(includes o26 p3)(includes o26 p10)(includes o26 p12)(includes o26 p14)(includes o26 p20)(includes o26 p36)(includes o26 p184)

(waiting o27)
(includes o27 p11)(includes o27 p27)(includes o27 p42)(includes o27 p94)(includes o27 p210)(includes o27 p220)(includes o27 p244)(includes o27 p250)

(waiting o28)
(includes o28 p7)(includes o28 p35)(includes o28 p36)(includes o28 p103)(includes o28 p221)

(waiting o29)
(includes o29 p19)(includes o29 p27)(includes o29 p74)

(waiting o30)
(includes o30 p4)(includes o30 p6)(includes o30 p12)(includes o30 p16)(includes o30 p22)(includes o30 p40)(includes o30 p42)(includes o30 p47)(includes o30 p69)(includes o30 p92)(includes o30 p96)(includes o30 p255)

(waiting o31)
(includes o31 p43)(includes o31 p61)(includes o31 p93)(includes o31 p213)(includes o31 p216)

(waiting o32)
(includes o32 p18)(includes o32 p57)(includes o32 p64)(includes o32 p98)(includes o32 p220)

(waiting o33)
(includes o33 p16)(includes o33 p17)(includes o33 p37)(includes o33 p43)(includes o33 p114)(includes o33 p131)(includes o33 p163)

(waiting o34)
(includes o34 p3)(includes o34 p6)(includes o34 p14)(includes o34 p39)(includes o34 p100)(includes o34 p228)

(waiting o35)
(includes o35 p16)(includes o35 p48)(includes o35 p81)(includes o35 p82)(includes o35 p91)(includes o35 p255)

(waiting o36)
(includes o36 p3)(includes o36 p12)(includes o36 p25)(includes o36 p41)(includes o36 p64)(includes o36 p129)

(waiting o37)
(includes o37 p33)(includes o37 p54)(includes o37 p63)(includes o37 p70)(includes o37 p199)

(waiting o38)
(includes o38 p9)(includes o38 p13)(includes o38 p18)(includes o38 p23)(includes o38 p26)(includes o38 p31)(includes o38 p37)(includes o38 p44)(includes o38 p59)(includes o38 p69)(includes o38 p88)(includes o38 p197)(includes o38 p238)

(waiting o39)
(includes o39 p61)(includes o39 p70)(includes o39 p71)(includes o39 p72)(includes o39 p74)(includes o39 p233)

(waiting o40)
(includes o40 p7)(includes o40 p9)(includes o40 p32)(includes o40 p39)(includes o40 p46)(includes o40 p84)(includes o40 p145)(includes o40 p227)

(waiting o41)
(includes o41 p11)(includes o41 p20)(includes o41 p25)(includes o41 p30)(includes o41 p52)(includes o41 p82)(includes o41 p87)(includes o41 p99)

(waiting o42)
(includes o42 p25)(includes o42 p42)(includes o42 p49)(includes o42 p51)(includes o42 p53)(includes o42 p93)(includes o42 p98)(includes o42 p226)

(waiting o43)
(includes o43 p72)(includes o43 p88)(includes o43 p112)

(waiting o44)
(includes o44 p5)(includes o44 p28)(includes o44 p70)(includes o44 p82)(includes o44 p108)(includes o44 p129)

(waiting o45)
(includes o45 p33)(includes o45 p40)(includes o45 p70)(includes o45 p115)

(waiting o46)
(includes o46 p9)(includes o46 p39)(includes o46 p64)(includes o46 p71)(includes o46 p72)(includes o46 p80)(includes o46 p88)(includes o46 p105)(includes o46 p148)(includes o46 p152)(includes o46 p208)

(waiting o47)
(includes o47 p49)(includes o47 p78)(includes o47 p230)(includes o47 p239)(includes o47 p241)

(waiting o48)
(includes o48 p25)(includes o48 p40)(includes o48 p72)(includes o48 p91)(includes o48 p157)(includes o48 p205)

(waiting o49)
(includes o49 p55)(includes o49 p208)(includes o49 p229)

(waiting o50)
(includes o50 p3)(includes o50 p11)(includes o50 p20)(includes o50 p30)(includes o50 p36)(includes o50 p38)(includes o50 p40)(includes o50 p64)(includes o50 p72)(includes o50 p80)(includes o50 p83)(includes o50 p179)(includes o50 p187)

(waiting o51)
(includes o51 p7)(includes o51 p12)(includes o51 p28)(includes o51 p44)(includes o51 p53)(includes o51 p94)(includes o51 p95)(includes o51 p119)(includes o51 p159)(includes o51 p173)

(waiting o52)
(includes o52 p21)(includes o52 p59)(includes o52 p67)(includes o52 p71)(includes o52 p102)(includes o52 p141)

(waiting o53)
(includes o53 p18)(includes o53 p36)(includes o53 p47)(includes o53 p48)(includes o53 p57)(includes o53 p59)(includes o53 p108)(includes o53 p109)

(waiting o54)
(includes o54 p41)(includes o54 p43)(includes o54 p48)(includes o54 p80)(includes o54 p90)(includes o54 p110)(includes o54 p241)

(waiting o55)
(includes o55 p44)(includes o55 p54)(includes o55 p67)(includes o55 p178)

(waiting o56)
(includes o56 p34)(includes o56 p57)(includes o56 p91)(includes o56 p113)(includes o56 p179)

(waiting o57)
(includes o57 p33)(includes o57 p37)(includes o57 p53)(includes o57 p59)(includes o57 p65)(includes o57 p77)(includes o57 p101)(includes o57 p143)(includes o57 p195)(includes o57 p246)

(waiting o58)
(includes o58 p53)(includes o58 p58)(includes o58 p64)(includes o58 p72)(includes o58 p74)(includes o58 p79)(includes o58 p84)(includes o58 p122)(includes o58 p127)

(waiting o59)
(includes o59 p12)(includes o59 p59)(includes o59 p81)(includes o59 p114)(includes o59 p125)(includes o59 p143)(includes o59 p179)

(waiting o60)
(includes o60 p10)(includes o60 p48)(includes o60 p59)(includes o60 p73)(includes o60 p198)

(waiting o61)
(includes o61 p33)(includes o61 p35)(includes o61 p51)(includes o61 p58)(includes o61 p74)(includes o61 p92)(includes o61 p96)(includes o61 p132)(includes o61 p167)

(waiting o62)
(includes o62 p19)(includes o62 p23)(includes o62 p56)(includes o62 p73)(includes o62 p84)(includes o62 p99)(includes o62 p160)(includes o62 p170)(includes o62 p254)

(waiting o63)
(includes o63 p14)(includes o63 p43)(includes o63 p54)(includes o63 p76)(includes o63 p92)(includes o63 p105)(includes o63 p126)(includes o63 p164)

(waiting o64)
(includes o64 p24)(includes o64 p67)(includes o64 p97)(includes o64 p100)(includes o64 p119)(includes o64 p120)(includes o64 p123)(includes o64 p131)

(waiting o65)
(includes o65 p3)(includes o65 p13)(includes o65 p37)(includes o65 p58)(includes o65 p60)(includes o65 p67)(includes o65 p71)(includes o65 p108)(includes o65 p127)(includes o65 p130)(includes o65 p142)(includes o65 p146)

(waiting o66)
(includes o66 p7)(includes o66 p12)(includes o66 p63)(includes o66 p66)(includes o66 p86)(includes o66 p95)(includes o66 p230)

(waiting o67)
(includes o67 p8)(includes o67 p23)(includes o67 p31)(includes o67 p41)(includes o67 p55)(includes o67 p56)(includes o67 p68)(includes o67 p83)(includes o67 p105)(includes o67 p110)(includes o67 p116)(includes o67 p118)(includes o67 p183)(includes o67 p185)(includes o67 p193)

(waiting o68)
(includes o68 p13)(includes o68 p23)(includes o68 p57)(includes o68 p58)(includes o68 p59)(includes o68 p65)(includes o68 p74)(includes o68 p85)(includes o68 p92)(includes o68 p112)(includes o68 p138)

(waiting o69)
(includes o69 p30)(includes o69 p35)(includes o69 p40)(includes o69 p49)(includes o69 p66)(includes o69 p84)(includes o69 p120)(includes o69 p136)

(waiting o70)
(includes o70 p19)(includes o70 p31)(includes o70 p32)(includes o70 p33)(includes o70 p34)(includes o70 p53)(includes o70 p55)(includes o70 p67)(includes o70 p94)(includes o70 p95)(includes o70 p220)

(waiting o71)
(includes o71 p18)(includes o71 p22)(includes o71 p30)(includes o71 p58)(includes o71 p74)(includes o71 p92)(includes o71 p94)(includes o71 p103)(includes o71 p108)(includes o71 p171)(includes o71 p223)

(waiting o72)
(includes o72 p4)(includes o72 p27)(includes o72 p55)(includes o72 p113)(includes o72 p123)(includes o72 p167)

(waiting o73)
(includes o73 p23)(includes o73 p54)(includes o73 p62)(includes o73 p99)(includes o73 p104)(includes o73 p122)(includes o73 p227)

(waiting o74)
(includes o74 p61)(includes o74 p69)(includes o74 p83)(includes o74 p92)(includes o74 p107)(includes o74 p121)(includes o74 p142)(includes o74 p146)(includes o74 p216)

(waiting o75)
(includes o75 p56)(includes o75 p130)(includes o75 p176)(includes o75 p248)

(waiting o76)
(includes o76 p50)(includes o76 p66)(includes o76 p86)(includes o76 p111)(includes o76 p151)(includes o76 p153)

(waiting o77)
(includes o77 p6)(includes o77 p28)(includes o77 p50)(includes o77 p84)(includes o77 p111)(includes o77 p116)(includes o77 p131)(includes o77 p181)(includes o77 p214)

(waiting o78)
(includes o78 p26)(includes o78 p27)(includes o78 p40)(includes o78 p90)(includes o78 p95)(includes o78 p107)(includes o78 p109)(includes o78 p119)(includes o78 p121)(includes o78 p124)

(waiting o79)
(includes o79 p8)(includes o79 p12)(includes o79 p40)(includes o79 p55)(includes o79 p79)(includes o79 p84)(includes o79 p114)

(waiting o80)
(includes o80 p28)(includes o80 p39)(includes o80 p59)(includes o80 p63)(includes o80 p87)(includes o80 p93)(includes o80 p94)(includes o80 p133)(includes o80 p155)

(waiting o81)
(includes o81 p11)(includes o81 p53)(includes o81 p136)(includes o81 p149)(includes o81 p170)(includes o81 p195)(includes o81 p214)

(waiting o82)
(includes o82 p56)(includes o82 p60)(includes o82 p93)(includes o82 p107)(includes o82 p129)(includes o82 p134)(includes o82 p140)(includes o82 p149)(includes o82 p183)(includes o82 p222)

(waiting o83)
(includes o83 p72)(includes o83 p131)(includes o83 p132)(includes o83 p134)(includes o83 p141)

(waiting o84)
(includes o84 p15)(includes o84 p37)(includes o84 p52)(includes o84 p58)(includes o84 p65)(includes o84 p66)(includes o84 p69)(includes o84 p210)(includes o84 p246)

(waiting o85)
(includes o85 p23)(includes o85 p34)(includes o85 p80)(includes o85 p102)(includes o85 p111)(includes o85 p179)

(waiting o86)
(includes o86 p28)(includes o86 p38)(includes o86 p92)(includes o86 p95)(includes o86 p97)(includes o86 p123)(includes o86 p221)

(waiting o87)
(includes o87 p50)(includes o87 p99)(includes o87 p117)(includes o87 p120)(includes o87 p147)

(waiting o88)
(includes o88 p28)(includes o88 p37)(includes o88 p94)(includes o88 p121)(includes o88 p132)(includes o88 p135)(includes o88 p190)

(waiting o89)
(includes o89 p44)(includes o89 p65)(includes o89 p85)(includes o89 p92)(includes o89 p99)(includes o89 p115)(includes o89 p133)(includes o89 p136)(includes o89 p142)(includes o89 p182)(includes o89 p192)

(waiting o90)
(includes o90 p33)(includes o90 p58)(includes o90 p61)(includes o90 p105)(includes o90 p107)(includes o90 p110)(includes o90 p142)(includes o90 p216)

(waiting o91)
(includes o91 p45)(includes o91 p51)(includes o91 p60)(includes o91 p81)(includes o91 p85)(includes o91 p88)(includes o91 p107)(includes o91 p113)(includes o91 p117)(includes o91 p126)(includes o91 p139)(includes o91 p200)(includes o91 p228)(includes o91 p241)

(waiting o92)
(includes o92 p23)(includes o92 p54)(includes o92 p58)(includes o92 p80)(includes o92 p87)(includes o92 p99)(includes o92 p102)(includes o92 p107)(includes o92 p121)(includes o92 p137)(includes o92 p146)(includes o92 p162)(includes o92 p234)

(waiting o93)
(includes o93 p33)(includes o93 p41)(includes o93 p75)(includes o93 p97)(includes o93 p98)(includes o93 p107)(includes o93 p154)(includes o93 p172)

(waiting o94)
(includes o94 p70)(includes o94 p74)(includes o94 p76)(includes o94 p78)(includes o94 p85)(includes o94 p110)(includes o94 p111)(includes o94 p112)(includes o94 p119)(includes o94 p121)(includes o94 p147)(includes o94 p170)(includes o94 p198)

(waiting o95)
(includes o95 p7)(includes o95 p91)(includes o95 p93)(includes o95 p136)(includes o95 p166)(includes o95 p196)

(waiting o96)
(includes o96 p33)(includes o96 p82)(includes o96 p137)(includes o96 p223)

(waiting o97)
(includes o97 p70)(includes o97 p91)(includes o97 p137)(includes o97 p165)(includes o97 p215)

(waiting o98)
(includes o98 p42)(includes o98 p68)(includes o98 p71)(includes o98 p90)(includes o98 p103)(includes o98 p112)(includes o98 p121)(includes o98 p125)(includes o98 p153)

(waiting o99)
(includes o99 p42)(includes o99 p75)(includes o99 p80)(includes o99 p102)(includes o99 p105)

(waiting o100)
(includes o100 p39)(includes o100 p48)(includes o100 p52)(includes o100 p68)(includes o100 p111)(includes o100 p124)(includes o100 p153)(includes o100 p176)

(waiting o101)
(includes o101 p26)(includes o101 p66)(includes o101 p79)(includes o101 p80)(includes o101 p118)(includes o101 p122)(includes o101 p156)(includes o101 p164)

(waiting o102)
(includes o102 p57)(includes o102 p58)(includes o102 p70)(includes o102 p75)(includes o102 p79)(includes o102 p88)(includes o102 p95)(includes o102 p113)(includes o102 p131)(includes o102 p132)(includes o102 p189)

(waiting o103)
(includes o103 p39)(includes o103 p59)(includes o103 p68)(includes o103 p81)(includes o103 p89)(includes o103 p96)(includes o103 p103)(includes o103 p117)(includes o103 p118)(includes o103 p121)(includes o103 p131)(includes o103 p139)(includes o103 p145)(includes o103 p173)(includes o103 p196)(includes o103 p197)

(waiting o104)
(includes o104 p72)(includes o104 p94)(includes o104 p127)(includes o104 p132)(includes o104 p153)

(waiting o105)
(includes o105 p33)(includes o105 p65)(includes o105 p84)(includes o105 p92)(includes o105 p96)(includes o105 p97)(includes o105 p99)(includes o105 p117)(includes o105 p222)

(waiting o106)
(includes o106 p86)(includes o106 p100)(includes o106 p110)(includes o106 p111)(includes o106 p132)(includes o106 p134)(includes o106 p144)(includes o106 p164)(includes o106 p236)

(waiting o107)
(includes o107 p43)(includes o107 p51)(includes o107 p94)(includes o107 p110)(includes o107 p112)(includes o107 p113)(includes o107 p129)(includes o107 p140)

(waiting o108)
(includes o108 p59)(includes o108 p65)(includes o108 p115)(includes o108 p158)(includes o108 p201)

(waiting o109)
(includes o109 p57)(includes o109 p64)(includes o109 p109)(includes o109 p156)(includes o109 p169)

(waiting o110)
(includes o110 p37)(includes o110 p61)(includes o110 p71)(includes o110 p104)(includes o110 p108)(includes o110 p157)(includes o110 p205)(includes o110 p233)

(waiting o111)
(includes o111 p39)(includes o111 p51)(includes o111 p62)(includes o111 p73)(includes o111 p114)(includes o111 p120)(includes o111 p217)

(waiting o112)
(includes o112 p42)(includes o112 p56)(includes o112 p79)(includes o112 p80)(includes o112 p98)(includes o112 p99)(includes o112 p100)(includes o112 p103)(includes o112 p105)(includes o112 p106)(includes o112 p112)(includes o112 p117)(includes o112 p159)(includes o112 p172)(includes o112 p213)

(waiting o113)
(includes o113 p64)(includes o113 p74)(includes o113 p79)(includes o113 p83)(includes o113 p87)(includes o113 p93)(includes o113 p102)(includes o113 p104)(includes o113 p119)(includes o113 p130)(includes o113 p172)(includes o113 p242)

(waiting o114)
(includes o114 p82)(includes o114 p84)(includes o114 p95)(includes o114 p103)(includes o114 p124)(includes o114 p164)(includes o114 p223)

(waiting o115)
(includes o115 p60)(includes o115 p76)(includes o115 p88)(includes o115 p89)(includes o115 p105)(includes o115 p112)(includes o115 p115)(includes o115 p126)(includes o115 p160)(includes o115 p179)

(waiting o116)
(includes o116 p51)(includes o116 p57)(includes o116 p100)(includes o116 p163)(includes o116 p210)

(waiting o117)
(includes o117 p63)(includes o117 p99)(includes o117 p102)(includes o117 p111)(includes o117 p162)(includes o117 p173)

(waiting o118)
(includes o118 p19)(includes o118 p75)(includes o118 p80)(includes o118 p110)(includes o118 p113)(includes o118 p132)(includes o118 p184)(includes o118 p245)

(waiting o119)
(includes o119 p159)(includes o119 p171)(includes o119 p194)(includes o119 p225)

(waiting o120)
(includes o120 p57)(includes o120 p75)(includes o120 p122)(includes o120 p140)(includes o120 p144)(includes o120 p148)(includes o120 p174)

(waiting o121)
(includes o121 p79)(includes o121 p90)(includes o121 p104)(includes o121 p111)(includes o121 p125)(includes o121 p155)(includes o121 p198)

(waiting o122)
(includes o122 p46)(includes o122 p86)(includes o122 p97)(includes o122 p114)(includes o122 p123)(includes o122 p143)(includes o122 p145)(includes o122 p150)(includes o122 p196)(includes o122 p251)

(waiting o123)
(includes o123 p15)(includes o123 p29)(includes o123 p35)(includes o123 p79)(includes o123 p117)(includes o123 p123)(includes o123 p128)(includes o123 p133)(includes o123 p142)(includes o123 p148)(includes o123 p155)

(waiting o124)
(includes o124 p90)(includes o124 p95)(includes o124 p96)(includes o124 p104)(includes o124 p110)(includes o124 p115)(includes o124 p123)(includes o124 p128)(includes o124 p160)(includes o124 p180)(includes o124 p236)

(waiting o125)
(includes o125 p75)(includes o125 p86)(includes o125 p124)(includes o125 p129)(includes o125 p136)(includes o125 p154)(includes o125 p177)(includes o125 p184)(includes o125 p200)

(waiting o126)
(includes o126 p65)(includes o126 p72)(includes o126 p84)(includes o126 p104)(includes o126 p118)(includes o126 p145)(includes o126 p165)(includes o126 p171)(includes o126 p187)(includes o126 p199)(includes o126 p206)

(waiting o127)
(includes o127 p81)(includes o127 p82)(includes o127 p86)(includes o127 p89)(includes o127 p155)(includes o127 p229)(includes o127 p245)

(waiting o128)
(includes o128 p94)(includes o128 p96)(includes o128 p106)(includes o128 p107)(includes o128 p133)(includes o128 p134)(includes o128 p188)

(waiting o129)
(includes o129 p12)(includes o129 p53)(includes o129 p95)(includes o129 p102)(includes o129 p117)(includes o129 p125)(includes o129 p131)(includes o129 p154)(includes o129 p162)(includes o129 p212)

(waiting o130)
(includes o130 p75)(includes o130 p112)(includes o130 p140)(includes o130 p156)(includes o130 p187)(includes o130 p190)

(waiting o131)
(includes o131 p55)(includes o131 p109)(includes o131 p118)(includes o131 p124)(includes o131 p138)(includes o131 p139)(includes o131 p189)(includes o131 p200)(includes o131 p242)

(waiting o132)
(includes o132 p9)(includes o132 p89)(includes o132 p116)(includes o132 p119)(includes o132 p123)(includes o132 p133)(includes o132 p134)(includes o132 p140)(includes o132 p165)(includes o132 p169)(includes o132 p199)(includes o132 p209)

(waiting o133)
(includes o133 p87)(includes o133 p97)(includes o133 p103)(includes o133 p110)(includes o133 p112)(includes o133 p120)(includes o133 p122)(includes o133 p127)(includes o133 p176)(includes o133 p195)

(waiting o134)
(includes o134 p91)(includes o134 p107)(includes o134 p110)(includes o134 p134)(includes o134 p150)(includes o134 p186)(includes o134 p195)

(waiting o135)
(includes o135 p47)(includes o135 p72)(includes o135 p81)(includes o135 p100)(includes o135 p129)(includes o135 p133)(includes o135 p135)(includes o135 p145)(includes o135 p180)(includes o135 p239)

(waiting o136)
(includes o136 p17)(includes o136 p58)(includes o136 p121)(includes o136 p138)(includes o136 p155)(includes o136 p214)(includes o136 p220)

(waiting o137)
(includes o137 p91)(includes o137 p138)(includes o137 p150)(includes o137 p151)(includes o137 p158)(includes o137 p162)(includes o137 p180)(includes o137 p222)

(waiting o138)
(includes o138 p49)(includes o138 p57)(includes o138 p62)(includes o138 p88)(includes o138 p134)(includes o138 p136)(includes o138 p161)(includes o138 p165)(includes o138 p172)(includes o138 p234)(includes o138 p246)

(waiting o139)
(includes o139 p101)(includes o139 p113)(includes o139 p121)(includes o139 p142)(includes o139 p204)(includes o139 p218)

(waiting o140)
(includes o140 p7)(includes o140 p46)(includes o140 p94)(includes o140 p121)(includes o140 p126)(includes o140 p165)(includes o140 p183)(includes o140 p184)(includes o140 p216)

(waiting o141)
(includes o141 p61)(includes o141 p86)(includes o141 p105)(includes o141 p109)(includes o141 p135)(includes o141 p158)(includes o141 p202)(includes o141 p229)

(waiting o142)
(includes o142 p62)(includes o142 p69)(includes o142 p78)(includes o142 p98)(includes o142 p102)(includes o142 p136)(includes o142 p145)

(waiting o143)
(includes o143 p121)(includes o143 p122)(includes o143 p147)(includes o143 p155)(includes o143 p171)(includes o143 p195)

(waiting o144)
(includes o144 p8)(includes o144 p140)(includes o144 p150)(includes o144 p200)(includes o144 p224)

(waiting o145)
(includes o145 p81)(includes o145 p109)(includes o145 p116)(includes o145 p127)(includes o145 p134)(includes o145 p142)(includes o145 p155)(includes o145 p207)

(waiting o146)
(includes o146 p42)(includes o146 p112)(includes o146 p122)(includes o146 p145)(includes o146 p146)(includes o146 p170)(includes o146 p176)(includes o146 p178)(includes o146 p196)(includes o146 p225)(includes o146 p239)

(waiting o147)
(includes o147 p84)(includes o147 p141)(includes o147 p143)(includes o147 p145)(includes o147 p156)(includes o147 p161)(includes o147 p184)(includes o147 p230)

(waiting o148)
(includes o148 p123)(includes o148 p126)(includes o148 p145)(includes o148 p154)(includes o148 p159)(includes o148 p172)(includes o148 p179)(includes o148 p182)(includes o148 p243)

(waiting o149)
(includes o149 p98)(includes o149 p107)(includes o149 p108)(includes o149 p126)(includes o149 p149)(includes o149 p158)(includes o149 p181)(includes o149 p183)

(waiting o150)
(includes o150 p82)(includes o150 p136)(includes o150 p157)

(waiting o151)
(includes o151 p79)(includes o151 p81)(includes o151 p105)(includes o151 p134)(includes o151 p135)(includes o151 p156)(includes o151 p172)(includes o151 p182)(includes o151 p187)(includes o151 p192)(includes o151 p201)(includes o151 p211)(includes o151 p214)

(waiting o152)
(includes o152 p74)(includes o152 p84)(includes o152 p135)(includes o152 p142)(includes o152 p189)(includes o152 p197)

(waiting o153)
(includes o153 p18)(includes o153 p114)(includes o153 p117)(includes o153 p121)(includes o153 p126)(includes o153 p131)(includes o153 p151)(includes o153 p158)(includes o153 p162)(includes o153 p172)(includes o153 p182)(includes o153 p189)(includes o153 p200)(includes o153 p223)

(waiting o154)
(includes o154 p73)(includes o154 p94)(includes o154 p155)(includes o154 p171)(includes o154 p175)(includes o154 p198)

(waiting o155)
(includes o155 p82)(includes o155 p84)(includes o155 p98)(includes o155 p108)(includes o155 p212)(includes o155 p247)

(waiting o156)
(includes o156 p88)(includes o156 p134)(includes o156 p175)(includes o156 p201)(includes o156 p213)

(waiting o157)
(includes o157 p43)(includes o157 p60)(includes o157 p80)(includes o157 p127)(includes o157 p140)(includes o157 p158)(includes o157 p160)(includes o157 p182)(includes o157 p183)(includes o157 p190)(includes o157 p195)(includes o157 p198)

(waiting o158)
(includes o158 p61)(includes o158 p112)(includes o158 p118)(includes o158 p129)(includes o158 p136)(includes o158 p157)(includes o158 p163)(includes o158 p177)(includes o158 p178)(includes o158 p183)(includes o158 p199)(includes o158 p231)

(waiting o159)
(includes o159 p47)(includes o159 p119)(includes o159 p154)(includes o159 p155)(includes o159 p211)(includes o159 p233)

(waiting o160)
(includes o160 p114)(includes o160 p143)(includes o160 p155)(includes o160 p168)(includes o160 p198)

(waiting o161)
(includes o161 p126)(includes o161 p131)(includes o161 p156)(includes o161 p168)(includes o161 p182)(includes o161 p188)(includes o161 p223)(includes o161 p238)(includes o161 p242)

(waiting o162)
(includes o162 p94)(includes o162 p123)(includes o162 p145)(includes o162 p148)(includes o162 p169)(includes o162 p180)(includes o162 p221)

(waiting o163)
(includes o163 p118)(includes o163 p132)(includes o163 p161)(includes o163 p169)(includes o163 p170)(includes o163 p175)(includes o163 p185)(includes o163 p197)(includes o163 p217)

(waiting o164)
(includes o164 p18)(includes o164 p103)(includes o164 p163)(includes o164 p171)(includes o164 p178)(includes o164 p186)(includes o164 p210)

(waiting o165)
(includes o165 p102)(includes o165 p123)(includes o165 p126)(includes o165 p133)(includes o165 p166)(includes o165 p177)(includes o165 p187)(includes o165 p202)

(waiting o166)
(includes o166 p134)(includes o166 p181)(includes o166 p183)(includes o166 p188)(includes o166 p217)(includes o166 p221)

(waiting o167)
(includes o167 p128)(includes o167 p169)(includes o167 p204)

(waiting o168)
(includes o168 p34)(includes o168 p119)(includes o168 p122)(includes o168 p169)(includes o168 p173)(includes o168 p186)(includes o168 p232)

(waiting o169)
(includes o169 p100)(includes o169 p135)(includes o169 p140)(includes o169 p211)

(waiting o170)
(includes o170 p124)(includes o170 p138)(includes o170 p170)(includes o170 p172)(includes o170 p173)(includes o170 p189)(includes o170 p212)(includes o170 p220)(includes o170 p227)(includes o170 p251)

(waiting o171)
(includes o171 p112)(includes o171 p136)(includes o171 p153)(includes o171 p157)(includes o171 p167)(includes o171 p171)(includes o171 p204)(includes o171 p229)(includes o171 p257)

(waiting o172)
(includes o172 p4)(includes o172 p14)(includes o172 p40)(includes o172 p45)(includes o172 p133)(includes o172 p141)(includes o172 p168)(includes o172 p211)(includes o172 p257)

(waiting o173)
(includes o173 p38)(includes o173 p127)(includes o173 p142)(includes o173 p148)(includes o173 p149)(includes o173 p160)(includes o173 p168)(includes o173 p186)(includes o173 p205)

(waiting o174)
(includes o174 p37)(includes o174 p62)(includes o174 p139)(includes o174 p140)(includes o174 p161)(includes o174 p171)(includes o174 p187)(includes o174 p191)(includes o174 p197)(includes o174 p198)(includes o174 p230)

(waiting o175)
(includes o175 p3)(includes o175 p76)(includes o175 p105)(includes o175 p107)(includes o175 p177)(includes o175 p184)(includes o175 p198)(includes o175 p205)(includes o175 p210)(includes o175 p213)(includes o175 p214)(includes o175 p221)

(waiting o176)
(includes o176 p55)(includes o176 p61)(includes o176 p127)(includes o176 p148)(includes o176 p165)(includes o176 p187)(includes o176 p244)

(waiting o177)
(includes o177 p16)(includes o177 p114)(includes o177 p116)(includes o177 p143)(includes o177 p154)(includes o177 p160)(includes o177 p164)(includes o177 p176)(includes o177 p186)(includes o177 p187)(includes o177 p197)(includes o177 p205)(includes o177 p226)(includes o177 p235)(includes o177 p251)(includes o177 p253)

(waiting o178)
(includes o178 p23)(includes o178 p140)(includes o178 p168)(includes o178 p204)(includes o178 p220)

(waiting o179)
(includes o179 p162)(includes o179 p174)(includes o179 p215)(includes o179 p229)(includes o179 p236)(includes o179 p242)(includes o179 p250)

(waiting o180)
(includes o180 p136)(includes o180 p161)(includes o180 p167)(includes o180 p181)(includes o180 p182)(includes o180 p209)(includes o180 p218)(includes o180 p227)

(waiting o181)
(includes o181 p68)(includes o181 p139)(includes o181 p145)(includes o181 p146)(includes o181 p163)(includes o181 p168)(includes o181 p191)(includes o181 p198)(includes o181 p214)(includes o181 p228)

(waiting o182)
(includes o182 p18)(includes o182 p164)(includes o182 p182)(includes o182 p183)(includes o182 p209)(includes o182 p241)

(waiting o183)
(includes o183 p67)(includes o183 p112)(includes o183 p136)(includes o183 p147)(includes o183 p158)(includes o183 p221)(includes o183 p246)

(waiting o184)
(includes o184 p20)(includes o184 p42)(includes o184 p164)(includes o184 p172)(includes o184 p183)(includes o184 p190)(includes o184 p252)

(waiting o185)
(includes o185 p59)(includes o185 p102)(includes o185 p113)(includes o185 p114)(includes o185 p148)(includes o185 p163)(includes o185 p189)(includes o185 p197)(includes o185 p206)(includes o185 p233)(includes o185 p243)

(waiting o186)
(includes o186 p78)(includes o186 p149)(includes o186 p191)(includes o186 p211)(includes o186 p240)

(waiting o187)
(includes o187 p128)(includes o187 p136)(includes o187 p168)(includes o187 p175)(includes o187 p177)(includes o187 p182)(includes o187 p187)(includes o187 p214)(includes o187 p216)(includes o187 p229)(includes o187 p234)(includes o187 p247)

(waiting o188)
(includes o188 p138)(includes o188 p151)(includes o188 p177)(includes o188 p190)(includes o188 p200)(includes o188 p232)(includes o188 p235)

(waiting o189)
(includes o189 p37)(includes o189 p157)(includes o189 p163)(includes o189 p188)(includes o189 p208)(includes o189 p214)

(waiting o190)
(includes o190 p21)(includes o190 p28)(includes o190 p30)(includes o190 p128)(includes o190 p164)(includes o190 p174)(includes o190 p175)(includes o190 p178)(includes o190 p216)(includes o190 p224)(includes o190 p238)(includes o190 p255)

(waiting o191)
(includes o191 p141)(includes o191 p157)(includes o191 p183)(includes o191 p193)(includes o191 p215)(includes o191 p247)

(waiting o192)
(includes o192 p60)(includes o192 p115)(includes o192 p182)(includes o192 p203)(includes o192 p234)

(waiting o193)
(includes o193 p60)(includes o193 p112)(includes o193 p145)(includes o193 p149)

(waiting o194)
(includes o194 p5)(includes o194 p8)(includes o194 p104)(includes o194 p120)(includes o194 p173)(includes o194 p197)(includes o194 p211)(includes o194 p218)

(waiting o195)
(includes o195 p115)(includes o195 p166)(includes o195 p171)(includes o195 p209)(includes o195 p210)(includes o195 p217)(includes o195 p219)(includes o195 p252)(includes o195 p256)

(waiting o196)
(includes o196 p123)(includes o196 p137)(includes o196 p169)(includes o196 p179)(includes o196 p180)(includes o196 p186)(includes o196 p191)(includes o196 p197)(includes o196 p203)(includes o196 p206)(includes o196 p219)(includes o196 p224)

(waiting o197)
(includes o197 p44)(includes o197 p83)(includes o197 p124)(includes o197 p145)(includes o197 p173)(includes o197 p179)(includes o197 p190)(includes o197 p198)(includes o197 p237)(includes o197 p252)

(waiting o198)
(includes o198 p42)(includes o198 p133)(includes o198 p145)(includes o198 p199)(includes o198 p208)(includes o198 p212)(includes o198 p214)(includes o198 p220)(includes o198 p244)(includes o198 p249)

(waiting o199)
(includes o199 p157)(includes o199 p161)(includes o199 p166)(includes o199 p191)(includes o199 p192)(includes o199 p200)(includes o199 p204)(includes o199 p209)(includes o199 p248)

(waiting o200)
(includes o200 p40)(includes o200 p120)(includes o200 p152)(includes o200 p182)(includes o200 p208)

(waiting o201)
(includes o201 p21)(includes o201 p124)(includes o201 p188)(includes o201 p190)(includes o201 p194)(includes o201 p201)(includes o201 p204)(includes o201 p217)

(waiting o202)
(includes o202 p113)(includes o202 p115)(includes o202 p164)(includes o202 p180)(includes o202 p226)(includes o202 p233)

(waiting o203)
(includes o203 p50)(includes o203 p111)(includes o203 p211)

(waiting o204)
(includes o204 p110)(includes o204 p145)(includes o204 p161)(includes o204 p165)(includes o204 p172)(includes o204 p198)(includes o204 p204)(includes o204 p226)(includes o204 p228)(includes o204 p234)(includes o204 p238)

(waiting o205)
(includes o205 p90)(includes o205 p111)(includes o205 p132)(includes o205 p181)(includes o205 p182)(includes o205 p185)(includes o205 p213)(includes o205 p228)(includes o205 p231)

(waiting o206)
(includes o206 p23)(includes o206 p56)(includes o206 p159)(includes o206 p171)(includes o206 p176)

(waiting o207)
(includes o207 p160)(includes o207 p187)(includes o207 p191)(includes o207 p210)(includes o207 p217)(includes o207 p236)

(waiting o208)
(includes o208 p27)(includes o208 p103)(includes o208 p212)(includes o208 p214)(includes o208 p216)(includes o208 p218)

(waiting o209)
(includes o209 p29)(includes o209 p57)(includes o209 p183)(includes o209 p189)(includes o209 p191)

(waiting o210)
(includes o210 p136)(includes o210 p166)(includes o210 p175)(includes o210 p200)(includes o210 p219)(includes o210 p243)

(waiting o211)
(includes o211 p51)(includes o211 p116)(includes o211 p148)(includes o211 p153)(includes o211 p212)(includes o211 p222)(includes o211 p234)

(waiting o212)
(includes o212 p4)(includes o212 p27)(includes o212 p37)(includes o212 p164)(includes o212 p166)(includes o212 p182)(includes o212 p192)(includes o212 p198)(includes o212 p199)(includes o212 p206)(includes o212 p207)(includes o212 p231)

(waiting o213)
(includes o213 p5)(includes o213 p88)(includes o213 p163)(includes o213 p187)(includes o213 p191)(includes o213 p202)(includes o213 p209)(includes o213 p217)(includes o213 p221)(includes o213 p240)(includes o213 p248)(includes o213 p250)

(waiting o214)
(includes o214 p44)(includes o214 p177)(includes o214 p215)(includes o214 p227)(includes o214 p253)

(waiting o215)
(includes o215 p72)(includes o215 p85)(includes o215 p192)(includes o215 p210)(includes o215 p219)(includes o215 p240)(includes o215 p253)

(waiting o216)
(includes o216 p84)(includes o216 p174)(includes o216 p198)(includes o216 p221)(includes o216 p225)(includes o216 p241)(includes o216 p249)

(waiting o217)
(includes o217 p63)(includes o217 p68)(includes o217 p172)(includes o217 p212)(includes o217 p256)

(waiting o218)
(includes o218 p152)(includes o218 p189)(includes o218 p206)

(waiting o219)
(includes o219 p181)(includes o219 p186)(includes o219 p210)(includes o219 p229)(includes o219 p236)(includes o219 p244)

(waiting o220)
(includes o220 p37)(includes o220 p65)(includes o220 p191)(includes o220 p216)(includes o220 p227)

(waiting o221)
(includes o221 p70)(includes o221 p243)(includes o221 p251)

(waiting o222)
(includes o222 p132)(includes o222 p140)(includes o222 p161)(includes o222 p184)(includes o222 p200)(includes o222 p202)(includes o222 p204)(includes o222 p219)(includes o222 p225)(includes o222 p252)

(waiting o223)
(includes o223 p10)(includes o223 p52)(includes o223 p64)(includes o223 p203)(includes o223 p215)(includes o223 p220)(includes o223 p232)(includes o223 p240)(includes o223 p246)

(waiting o224)
(includes o224 p71)(includes o224 p96)(includes o224 p151)(includes o224 p162)(includes o224 p176)(includes o224 p196)(includes o224 p212)

(waiting o225)
(includes o225 p121)(includes o225 p169)(includes o225 p196)(includes o225 p200)(includes o225 p236)

(waiting o226)
(includes o226 p39)(includes o226 p82)(includes o226 p196)(includes o226 p197)(includes o226 p203)(includes o226 p210)(includes o226 p213)(includes o226 p226)(includes o226 p241)(includes o226 p245)(includes o226 p250)

(waiting o227)
(includes o227 p43)(includes o227 p146)(includes o227 p184)(includes o227 p186)(includes o227 p188)(includes o227 p191)(includes o227 p194)(includes o227 p207)(includes o227 p214)(includes o227 p226)(includes o227 p228)

(waiting o228)
(includes o228 p57)(includes o228 p172)(includes o228 p181)(includes o228 p232)(includes o228 p237)(includes o228 p242)

(waiting o229)
(includes o229 p22)(includes o229 p67)(includes o229 p126)(includes o229 p223)(includes o229 p227)(includes o229 p236)(includes o229 p245)(includes o229 p251)(includes o229 p256)

(waiting o230)
(includes o230 p7)(includes o230 p22)(includes o230 p125)(includes o230 p142)(includes o230 p212)(includes o230 p223)(includes o230 p241)(includes o230 p249)(includes o230 p252)

(waiting o231)
(includes o231 p101)(includes o231 p206)(includes o231 p211)(includes o231 p213)

(waiting o232)
(includes o232 p42)(includes o232 p76)(includes o232 p197)(includes o232 p201)(includes o232 p223)(includes o232 p241)(includes o232 p245)(includes o232 p249)

(waiting o233)
(includes o233 p86)(includes o233 p167)(includes o233 p168)(includes o233 p225)(includes o233 p247)(includes o233 p250)(includes o233 p251)

(waiting o234)
(includes o234 p51)(includes o234 p170)(includes o234 p237)(includes o234 p240)(includes o234 p244)(includes o234 p250)(includes o234 p253)

(waiting o235)
(includes o235 p185)(includes o235 p188)(includes o235 p195)(includes o235 p202)(includes o235 p210)(includes o235 p220)(includes o235 p249)

(waiting o236)
(includes o236 p67)(includes o236 p93)(includes o236 p175)(includes o236 p230)(includes o236 p249)

(waiting o237)
(includes o237 p103)(includes o237 p124)(includes o237 p166)(includes o237 p202)(includes o237 p203)(includes o237 p220)(includes o237 p226)(includes o237 p246)

(waiting o238)
(includes o238 p8)(includes o238 p159)(includes o238 p197)(includes o238 p216)(includes o238 p235)(includes o238 p241)

(waiting o239)
(includes o239 p210)(includes o239 p211)(includes o239 p233)(includes o239 p254)(includes o239 p255)

(waiting o240)
(includes o240 p105)(includes o240 p161)(includes o240 p163)(includes o240 p184)(includes o240 p211)(includes o240 p212)(includes o240 p213)(includes o240 p220)(includes o240 p240)(includes o240 p252)

(waiting o241)
(includes o241 p86)(includes o241 p238)(includes o241 p247)

(waiting o242)
(includes o242 p175)(includes o242 p180)(includes o242 p191)(includes o242 p251)(includes o242 p255)

(waiting o243)
(includes o243 p51)(includes o243 p61)(includes o243 p75)

(waiting o244)
(includes o244 p201)(includes o244 p246)

(waiting o245)
(includes o245 p47)(includes o245 p103)(includes o245 p175)(includes o245 p196)(includes o245 p203)(includes o245 p224)(includes o245 p233)

(waiting o246)
(includes o246 p65)(includes o246 p197)(includes o246 p209)(includes o246 p233)

(waiting o247)
(includes o247 p185)(includes o247 p203)(includes o247 p245)

(waiting o248)
(includes o248 p69)(includes o248 p198)(includes o248 p206)(includes o248 p237)(includes o248 p238)(includes o248 p247)(includes o248 p250)

(waiting o249)
(includes o249 p182)(includes o249 p233)

(waiting o250)
(includes o250 p54)(includes o250 p138)(includes o250 p184)(includes o250 p185)(includes o250 p187)(includes o250 p204)(includes o250 p208)(includes o250 p212)(includes o250 p243)(includes o250 p257)

(waiting o251)
(includes o251 p1)(includes o251 p66)(includes o251 p122)(includes o251 p191)(includes o251 p245)

(waiting o252)
(includes o252 p173)(includes o252 p177)(includes o252 p214)(includes o252 p215)(includes o252 p217)(includes o252 p224)

(waiting o253)
(includes o253 p88)(includes o253 p111)(includes o253 p175)(includes o253 p218)(includes o253 p239)

(waiting o254)
(includes o254 p90)(includes o254 p96)(includes o254 p130)(includes o254 p210)(includes o254 p223)(includes o254 p233)(includes o254 p250)

(waiting o255)
(includes o255 p105)(includes o255 p134)(includes o255 p156)(includes o255 p159)(includes o255 p192)(includes o255 p233)(includes o255 p238)(includes o255 p253)(includes o255 p256)

(waiting o256)
(includes o256 p117)(includes o256 p241)(includes o256 p248)

(waiting o257)
(includes o257 p190)(includes o257 p194)(includes o257 p234)(includes o257 p239)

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
))
(:metric minimize (total-cost))

)

