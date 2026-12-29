(define (problem os)
(:domain openstacks-sequencedstrips-nonADL)
(:objects
n0 n1 n2 n3 n4 n5 n6 n7 n8 n9 n10 n11 n12 n13 n14 n15 n16 n17 n18 n19 n20 n21 n22 n23 n24 n25 n26 n27 n28 n29 n30 n31 n32 n33 n34 n35 n36 n37 n38 n39 n40 n41 n42 n43 n44 n45 n46 n47 n48 n49 n50 n51 n52 n53 n54 n55 n56 n57 n58 n59 n60 n61 n62 n63 n64 n65 n66 n67 n68 n69 n70 n71 n72 n73 n74 n75 n76 n77 n78 n79 n80 n81 n82 n83 n84 n85 n86 n87 n88 n89 n90 n91 n92 n93 n94 n95 n96 n97 n98 n99 n100 n101 n102 n103 n104 n105 n106 n107 n108 n109 n110 n111 n112 n113 n114 n115 n116 n117 n118 n119 n120 n121 n122 n123 n124 n125 n126 n127 n128 n129 n130 n131 n132 n133 n134 n135 n136 n137 n138 n139 n140 n141 n142 n143 n144 n145 n146 n147 n148 n149 n150 n151 n152 n153 n154 n155 n156 n157 n158 n159 n160 n161 n162 n163 n164 n165 n166 n167 n168 n169 n170 n171 n172 n173 n174 n175 n176 n177 n178 n179 n180 n181 n182 n183 n184 n185 n186 n187 n188 n189 n190 n191 n192 n193 n194 n195 n196 n197 n198 n199 n200 n201 n202 n203 n204 n205 n206 n207 n208 n209 n210 n211 n212 n213 n214 n215 n216 n217 n218 n219 n220 n221  - count
)

(:init
(next-count n0 n1) (next-count n1 n2) (next-count n2 n3) (next-count n3 n4) (next-count n4 n5) (next-count n5 n6) (next-count n6 n7) (next-count n7 n8) (next-count n8 n9) (next-count n9 n10) (next-count n10 n11) (next-count n11 n12) (next-count n12 n13) (next-count n13 n14) (next-count n14 n15) (next-count n15 n16) (next-count n16 n17) (next-count n17 n18) (next-count n18 n19) (next-count n19 n20) (next-count n20 n21) (next-count n21 n22) (next-count n22 n23) (next-count n23 n24) (next-count n24 n25) (next-count n25 n26) (next-count n26 n27) (next-count n27 n28) (next-count n28 n29) (next-count n29 n30) (next-count n30 n31) (next-count n31 n32) (next-count n32 n33) (next-count n33 n34) (next-count n34 n35) (next-count n35 n36) (next-count n36 n37) (next-count n37 n38) (next-count n38 n39) (next-count n39 n40) (next-count n40 n41) (next-count n41 n42) (next-count n42 n43) (next-count n43 n44) (next-count n44 n45) (next-count n45 n46) (next-count n46 n47) (next-count n47 n48) (next-count n48 n49) (next-count n49 n50) (next-count n50 n51) (next-count n51 n52) (next-count n52 n53) (next-count n53 n54) (next-count n54 n55) (next-count n55 n56) (next-count n56 n57) (next-count n57 n58) (next-count n58 n59) (next-count n59 n60) (next-count n60 n61) (next-count n61 n62) (next-count n62 n63) (next-count n63 n64) (next-count n64 n65) (next-count n65 n66) (next-count n66 n67) (next-count n67 n68) (next-count n68 n69) (next-count n69 n70) (next-count n70 n71) (next-count n71 n72) (next-count n72 n73) (next-count n73 n74) (next-count n74 n75) (next-count n75 n76) (next-count n76 n77) (next-count n77 n78) (next-count n78 n79) (next-count n79 n80) (next-count n80 n81) (next-count n81 n82) (next-count n82 n83) (next-count n83 n84) (next-count n84 n85) (next-count n85 n86) (next-count n86 n87) (next-count n87 n88) (next-count n88 n89) (next-count n89 n90) (next-count n90 n91) (next-count n91 n92) (next-count n92 n93) (next-count n93 n94) (next-count n94 n95) (next-count n95 n96) (next-count n96 n97) (next-count n97 n98) (next-count n98 n99) (next-count n99 n100) (next-count n100 n101) (next-count n101 n102) (next-count n102 n103) (next-count n103 n104) (next-count n104 n105) (next-count n105 n106) (next-count n106 n107) (next-count n107 n108) (next-count n108 n109) (next-count n109 n110) (next-count n110 n111) (next-count n111 n112) (next-count n112 n113) (next-count n113 n114) (next-count n114 n115) (next-count n115 n116) (next-count n116 n117) (next-count n117 n118) (next-count n118 n119) (next-count n119 n120) (next-count n120 n121) (next-count n121 n122) (next-count n122 n123) (next-count n123 n124) (next-count n124 n125) (next-count n125 n126) (next-count n126 n127) (next-count n127 n128) (next-count n128 n129) (next-count n129 n130) (next-count n130 n131) (next-count n131 n132) (next-count n132 n133) (next-count n133 n134) (next-count n134 n135) (next-count n135 n136) (next-count n136 n137) (next-count n137 n138) (next-count n138 n139) (next-count n139 n140) (next-count n140 n141) (next-count n141 n142) (next-count n142 n143) (next-count n143 n144) (next-count n144 n145) (next-count n145 n146) (next-count n146 n147) (next-count n147 n148) (next-count n148 n149) (next-count n149 n150) (next-count n150 n151) (next-count n151 n152) (next-count n152 n153) (next-count n153 n154) (next-count n154 n155) (next-count n155 n156) (next-count n156 n157) (next-count n157 n158) (next-count n158 n159) (next-count n159 n160) (next-count n160 n161) (next-count n161 n162) (next-count n162 n163) (next-count n163 n164) (next-count n164 n165) (next-count n165 n166) (next-count n166 n167) (next-count n167 n168) (next-count n168 n169) (next-count n169 n170) (next-count n170 n171) (next-count n171 n172) (next-count n172 n173) (next-count n173 n174) (next-count n174 n175) (next-count n175 n176) (next-count n176 n177) (next-count n177 n178) (next-count n178 n179) (next-count n179 n180) (next-count n180 n181) (next-count n181 n182) (next-count n182 n183) (next-count n183 n184) (next-count n184 n185) (next-count n185 n186) (next-count n186 n187) (next-count n187 n188) (next-count n188 n189) (next-count n189 n190) (next-count n190 n191) (next-count n191 n192) (next-count n192 n193) (next-count n193 n194) (next-count n194 n195) (next-count n195 n196) (next-count n196 n197) (next-count n197 n198) (next-count n198 n199) (next-count n199 n200) (next-count n200 n201) (next-count n201 n202) (next-count n202 n203) (next-count n203 n204) (next-count n204 n205) (next-count n205 n206) (next-count n206 n207) (next-count n207 n208) (next-count n208 n209) (next-count n209 n210) (next-count n210 n211) (next-count n211 n212) (next-count n212 n213) (next-count n213 n214) (next-count n214 n215) (next-count n215 n216) (next-count n216 n217) (next-count n217 n218) (next-count n218 n219) (next-count n219 n220) (next-count n220 n221) 
(stacks-avail n0)

(waiting o1)
(includes o1 p5)(includes o1 p14)(includes o1 p179)(includes o1 p218)

(waiting o2)
(includes o2 p4)(includes o2 p34)(includes o2 p41)(includes o2 p98)(includes o2 p184)

(waiting o3)
(includes o3 p209)(includes o3 p221)

(waiting o4)
(includes o4 p12)(includes o4 p19)(includes o4 p21)(includes o4 p58)(includes o4 p85)(includes o4 p190)(includes o4 p204)

(waiting o5)
(includes o5 p5)(includes o5 p8)(includes o5 p22)(includes o5 p134)(includes o5 p157)(includes o5 p184)

(waiting o6)
(includes o6 p6)(includes o6 p38)(includes o6 p71)(includes o6 p130)

(waiting o7)
(includes o7 p16)(includes o7 p18)(includes o7 p23)(includes o7 p42)(includes o7 p62)(includes o7 p112)(includes o7 p214)

(waiting o8)
(includes o8 p17)(includes o8 p18)(includes o8 p34)(includes o8 p124)(includes o8 p145)(includes o8 p193)

(waiting o9)
(includes o9 p6)(includes o9 p11)(includes o9 p26)(includes o9 p47)(includes o9 p70)(includes o9 p179)(includes o9 p186)

(waiting o10)
(includes o10 p3)(includes o10 p24)(includes o10 p108)

(waiting o11)
(includes o11 p39)(includes o11 p67)(includes o11 p69)(includes o11 p128)(includes o11 p219)

(waiting o12)
(includes o12 p20)(includes o12 p30)(includes o12 p35)(includes o12 p45)(includes o12 p47)(includes o12 p65)(includes o12 p83)(includes o12 p85)(includes o12 p191)

(waiting o13)
(includes o13 p10)(includes o13 p57)(includes o13 p62)(includes o13 p139)

(waiting o14)
(includes o14 p28)(includes o14 p35)(includes o14 p41)(includes o14 p74)(includes o14 p106)

(waiting o15)
(includes o15 p2)(includes o15 p13)(includes o15 p21)(includes o15 p22)(includes o15 p23)(includes o15 p32)(includes o15 p38)(includes o15 p41)(includes o15 p160)(includes o15 p191)

(waiting o16)
(includes o16 p14)(includes o16 p19)(includes o16 p84)(includes o16 p85)(includes o16 p90)(includes o16 p171)(includes o16 p199)

(waiting o17)
(includes o17 p3)(includes o17 p6)(includes o17 p63)(includes o17 p69)(includes o17 p163)

(waiting o18)
(includes o18 p29)(includes o18 p62)(includes o18 p87)(includes o18 p187)(includes o18 p210)

(waiting o19)
(includes o19 p29)

(waiting o20)
(includes o20 p4)(includes o20 p16)(includes o20 p22)(includes o20 p26)(includes o20 p45)(includes o20 p89)(includes o20 p164)

(waiting o21)
(includes o21 p18)(includes o21 p35)(includes o21 p48)(includes o21 p87)(includes o21 p131)(includes o21 p206)

(waiting o22)
(includes o22 p8)(includes o22 p12)(includes o22 p15)(includes o22 p20)(includes o22 p23)(includes o22 p48)(includes o22 p78)(includes o22 p173)(includes o22 p190)

(waiting o23)
(includes o23 p1)(includes o23 p35)(includes o23 p53)(includes o23 p74)(includes o23 p103)

(waiting o24)
(includes o24 p2)(includes o24 p23)(includes o24 p44)(includes o24 p56)(includes o24 p82)(includes o24 p137)

(waiting o25)
(includes o25 p7)(includes o25 p11)(includes o25 p30)(includes o25 p32)(includes o25 p112)(includes o25 p172)

(waiting o26)
(includes o26 p11)(includes o26 p15)(includes o26 p22)(includes o26 p35)(includes o26 p182)

(waiting o27)
(includes o27 p11)(includes o27 p18)(includes o27 p31)(includes o27 p32)(includes o27 p52)(includes o27 p56)(includes o27 p220)

(waiting o28)
(includes o28 p22)(includes o28 p45)(includes o28 p54)(includes o28 p58)(includes o28 p59)(includes o28 p76)(includes o28 p93)(includes o28 p115)(includes o28 p157)

(waiting o29)
(includes o29 p5)(includes o29 p15)(includes o29 p28)(includes o29 p44)(includes o29 p64)(includes o29 p88)(includes o29 p192)

(waiting o30)
(includes o30 p55)(includes o30 p59)(includes o30 p64)(includes o30 p86)(includes o30 p144)

(waiting o31)
(includes o31 p25)(includes o31 p61)(includes o31 p84)(includes o31 p127)(includes o31 p132)

(waiting o32)
(includes o32 p4)(includes o32 p7)(includes o32 p46)(includes o32 p55)(includes o32 p199)

(waiting o33)
(includes o33 p2)(includes o33 p41)(includes o33 p57)(includes o33 p58)(includes o33 p94)(includes o33 p199)

(waiting o34)
(includes o34 p8)(includes o34 p87)(includes o34 p106)

(waiting o35)
(includes o35 p18)(includes o35 p34)(includes o35 p38)(includes o35 p41)(includes o35 p49)(includes o35 p60)(includes o35 p64)(includes o35 p87)(includes o35 p118)

(waiting o36)
(includes o36 p63)(includes o36 p96)(includes o36 p117)(includes o36 p210)

(waiting o37)
(includes o37 p9)(includes o37 p43)(includes o37 p54)(includes o37 p76)(includes o37 p161)(includes o37 p179)

(waiting o38)
(includes o38 p22)(includes o38 p51)(includes o38 p58)(includes o38 p221)

(waiting o39)
(includes o39 p6)(includes o39 p55)(includes o39 p59)(includes o39 p77)(includes o39 p195)

(waiting o40)
(includes o40 p15)(includes o40 p59)(includes o40 p159)

(waiting o41)
(includes o41 p4)(includes o41 p5)(includes o41 p24)(includes o41 p27)(includes o41 p38)(includes o41 p42)(includes o41 p54)

(waiting o42)
(includes o42 p7)(includes o42 p33)(includes o42 p61)(includes o42 p104)(includes o42 p109)(includes o42 p113)

(waiting o43)
(includes o43 p5)(includes o43 p6)(includes o43 p29)(includes o43 p31)(includes o43 p37)(includes o43 p38)(includes o43 p51)(includes o43 p73)(includes o43 p88)(includes o43 p175)(includes o43 p203)

(waiting o44)
(includes o44 p16)(includes o44 p23)(includes o44 p44)(includes o44 p53)(includes o44 p58)(includes o44 p112)

(waiting o45)
(includes o45 p35)(includes o45 p39)(includes o45 p81)(includes o45 p82)(includes o45 p108)(includes o45 p136)

(waiting o46)
(includes o46 p35)(includes o46 p57)(includes o46 p60)(includes o46 p90)(includes o46 p184)

(waiting o47)
(includes o47 p5)(includes o47 p15)(includes o47 p38)(includes o47 p62)(includes o47 p66)(includes o47 p94)(includes o47 p108)

(waiting o48)
(includes o48 p40)(includes o48 p62)(includes o48 p70)(includes o48 p71)

(waiting o49)
(includes o49 p52)(includes o49 p53)(includes o49 p73)(includes o49 p77)(includes o49 p95)(includes o49 p117)

(waiting o50)
(includes o50 p5)(includes o50 p20)(includes o50 p30)(includes o50 p39)(includes o50 p55)(includes o50 p58)(includes o50 p61)(includes o50 p63)(includes o50 p119)(includes o50 p133)

(waiting o51)
(includes o51 p20)(includes o51 p24)(includes o51 p28)(includes o51 p46)(includes o51 p52)(includes o51 p55)(includes o51 p59)(includes o51 p67)(includes o51 p75)(includes o51 p87)(includes o51 p91)(includes o51 p96)(includes o51 p105)(includes o51 p118)(includes o51 p152)

(waiting o52)
(includes o52 p5)(includes o52 p17)(includes o52 p21)(includes o52 p28)(includes o52 p40)(includes o52 p47)(includes o52 p62)(includes o52 p76)

(waiting o53)
(includes o53 p9)(includes o53 p24)(includes o53 p39)(includes o53 p46)(includes o53 p110)

(waiting o54)
(includes o54 p21)(includes o54 p27)(includes o54 p28)(includes o54 p41)(includes o54 p50)(includes o54 p56)(includes o54 p68)(includes o54 p90)(includes o54 p93)(includes o54 p171)

(waiting o55)
(includes o55 p5)(includes o55 p108)

(waiting o56)
(includes o56 p66)(includes o56 p71)

(waiting o57)
(includes o57 p25)(includes o57 p39)(includes o57 p44)(includes o57 p49)(includes o57 p57)(includes o57 p62)(includes o57 p68)(includes o57 p70)(includes o57 p81)(includes o57 p84)(includes o57 p127)

(waiting o58)
(includes o58 p5)(includes o58 p38)(includes o58 p62)(includes o58 p69)(includes o58 p86)(includes o58 p93)(includes o58 p105)(includes o58 p172)(includes o58 p194)

(waiting o59)
(includes o59 p3)(includes o59 p40)(includes o59 p53)(includes o59 p68)(includes o59 p71)(includes o59 p107)

(waiting o60)
(includes o60 p44)(includes o60 p62)(includes o60 p64)(includes o60 p65)(includes o60 p114)(includes o60 p132)(includes o60 p146)(includes o60 p191)

(waiting o61)
(includes o61 p15)(includes o61 p29)(includes o61 p37)(includes o61 p63)(includes o61 p101)(includes o61 p134)

(waiting o62)
(includes o62 p18)(includes o62 p20)(includes o62 p56)(includes o62 p60)(includes o62 p86)(includes o62 p110)(includes o62 p119)

(waiting o63)
(includes o63 p2)(includes o63 p46)(includes o63 p76)(includes o63 p114)(includes o63 p117)(includes o63 p126)

(waiting o64)
(includes o64 p21)(includes o64 p26)(includes o64 p52)(includes o64 p70)(includes o64 p71)(includes o64 p93)(includes o64 p105)(includes o64 p111)(includes o64 p150)(includes o64 p156)(includes o64 p197)

(waiting o65)
(includes o65 p45)(includes o65 p47)(includes o65 p94)(includes o65 p128)

(waiting o66)
(includes o66 p58)(includes o66 p93)(includes o66 p128)(includes o66 p135)

(waiting o67)
(includes o67 p16)(includes o67 p25)(includes o67 p52)(includes o67 p62)(includes o67 p64)(includes o67 p73)(includes o67 p86)(includes o67 p161)

(waiting o68)
(includes o68 p67)(includes o68 p68)(includes o68 p81)(includes o68 p114)(includes o68 p136)

(waiting o69)
(includes o69 p34)(includes o69 p36)(includes o69 p44)(includes o69 p51)(includes o69 p69)(includes o69 p73)(includes o69 p75)(includes o69 p219)

(waiting o70)
(includes o70 p1)(includes o70 p11)(includes o70 p37)(includes o70 p45)(includes o70 p69)(includes o70 p70)(includes o70 p84)(includes o70 p89)(includes o70 p96)

(waiting o71)
(includes o71 p51)(includes o71 p59)(includes o71 p66)(includes o71 p85)(includes o71 p119)

(waiting o72)
(includes o72 p46)(includes o72 p48)(includes o72 p59)(includes o72 p69)(includes o72 p97)

(waiting o73)
(includes o73 p24)(includes o73 p37)(includes o73 p53)(includes o73 p91)(includes o73 p97)(includes o73 p123)(includes o73 p124)(includes o73 p136)(includes o73 p161)

(waiting o74)
(includes o74 p22)(includes o74 p37)(includes o74 p60)(includes o74 p86)(includes o74 p89)(includes o74 p184)

(waiting o75)
(includes o75 p19)(includes o75 p93)(includes o75 p109)(includes o75 p178)

(waiting o76)
(includes o76 p93)(includes o76 p113)(includes o76 p133)(includes o76 p198)(includes o76 p211)

(waiting o77)
(includes o77 p57)(includes o77 p65)(includes o77 p98)(includes o77 p106)

(waiting o78)
(includes o78 p17)(includes o78 p57)(includes o78 p67)(includes o78 p76)(includes o78 p109)(includes o78 p122)(includes o78 p187)

(waiting o79)
(includes o79 p26)(includes o79 p38)(includes o79 p47)(includes o79 p85)(includes o79 p115)(includes o79 p131)

(waiting o80)
(includes o80 p28)(includes o80 p41)(includes o80 p81)(includes o80 p89)(includes o80 p91)(includes o80 p98)(includes o80 p99)(includes o80 p110)(includes o80 p116)(includes o80 p209)

(waiting o81)
(includes o81 p22)(includes o81 p58)(includes o81 p77)(includes o81 p81)(includes o81 p83)(includes o81 p87)(includes o81 p95)(includes o81 p114)(includes o81 p195)

(waiting o82)
(includes o82 p32)(includes o82 p79)(includes o82 p94)(includes o82 p101)(includes o82 p115)(includes o82 p182)

(waiting o83)
(includes o83 p29)(includes o83 p39)(includes o83 p72)(includes o83 p83)(includes o83 p98)(includes o83 p101)(includes o83 p145)

(waiting o84)
(includes o84 p5)(includes o84 p15)(includes o84 p45)(includes o84 p50)(includes o84 p59)(includes o84 p74)(includes o84 p88)(includes o84 p96)(includes o84 p97)(includes o84 p99)(includes o84 p124)(includes o84 p178)

(waiting o85)
(includes o85 p30)(includes o85 p52)(includes o85 p66)(includes o85 p82)(includes o85 p105)(includes o85 p146)

(waiting o86)
(includes o86 p40)(includes o86 p49)(includes o86 p51)(includes o86 p75)(includes o86 p83)(includes o86 p84)(includes o86 p103)(includes o86 p118)(includes o86 p121)(includes o86 p127)

(waiting o87)
(includes o87 p33)(includes o87 p45)(includes o87 p68)(includes o87 p70)(includes o87 p73)(includes o87 p131)(includes o87 p148)

(waiting o88)
(includes o88 p22)(includes o88 p48)(includes o88 p87)(includes o88 p100)(includes o88 p106)(includes o88 p109)(includes o88 p133)

(waiting o89)
(includes o89 p32)(includes o89 p40)(includes o89 p91)(includes o89 p96)(includes o89 p104)(includes o89 p110)

(waiting o90)
(includes o90 p19)(includes o90 p20)(includes o90 p48)(includes o90 p69)(includes o90 p84)(includes o90 p117)(includes o90 p126)

(waiting o91)
(includes o91 p70)(includes o91 p80)(includes o91 p86)(includes o91 p92)(includes o91 p102)(includes o91 p106)(includes o91 p122)(includes o91 p124)(includes o91 p133)

(waiting o92)
(includes o92 p71)(includes o92 p86)(includes o92 p92)(includes o92 p99)(includes o92 p101)(includes o92 p107)(includes o92 p119)(includes o92 p125)

(waiting o93)
(includes o93 p28)(includes o93 p46)(includes o93 p67)(includes o93 p103)(includes o93 p140)

(waiting o94)
(includes o94 p4)(includes o94 p11)(includes o94 p57)(includes o94 p71)(includes o94 p72)(includes o94 p75)(includes o94 p97)(includes o94 p104)(includes o94 p109)

(waiting o95)
(includes o95 p39)(includes o95 p49)(includes o95 p105)(includes o95 p137)

(waiting o96)
(includes o96 p23)(includes o96 p49)(includes o96 p53)(includes o96 p65)(includes o96 p96)(includes o96 p112)(includes o96 p190)(includes o96 p212)

(waiting o97)
(includes o97 p9)(includes o97 p29)(includes o97 p77)(includes o97 p120)(includes o97 p150)(includes o97 p159)(includes o97 p162)

(waiting o98)
(includes o98 p30)(includes o98 p60)(includes o98 p73)(includes o98 p127)(includes o98 p170)

(waiting o99)
(includes o99 p11)(includes o99 p72)(includes o99 p91)(includes o99 p109)(includes o99 p126)(includes o99 p153)

(waiting o100)
(includes o100 p59)(includes o100 p67)(includes o100 p107)(includes o100 p123)(includes o100 p131)(includes o100 p134)(includes o100 p141)(includes o100 p152)(includes o100 p203)(includes o100 p217)

(waiting o101)
(includes o101 p53)(includes o101 p94)(includes o101 p107)(includes o101 p116)(includes o101 p118)(includes o101 p132)(includes o101 p168)

(waiting o102)
(includes o102 p87)(includes o102 p92)(includes o102 p99)(includes o102 p128)(includes o102 p159)(includes o102 p198)

(waiting o103)
(includes o103 p33)(includes o103 p80)(includes o103 p84)(includes o103 p98)(includes o103 p118)(includes o103 p138)(includes o103 p219)

(waiting o104)
(includes o104 p47)(includes o104 p87)(includes o104 p104)(includes o104 p127)(includes o104 p183)

(waiting o105)
(includes o105 p51)(includes o105 p158)

(waiting o106)
(includes o106 p47)(includes o106 p64)(includes o106 p68)(includes o106 p74)(includes o106 p77)(includes o106 p85)(includes o106 p96)(includes o106 p117)(includes o106 p130)(includes o106 p132)(includes o106 p152)(includes o106 p192)

(waiting o107)
(includes o107 p87)(includes o107 p89)(includes o107 p109)(includes o107 p127)(includes o107 p132)

(waiting o108)
(includes o108 p57)(includes o108 p61)(includes o108 p74)(includes o108 p88)(includes o108 p101)(includes o108 p131)(includes o108 p153)

(waiting o109)
(includes o109 p43)(includes o109 p103)(includes o109 p115)(includes o109 p161)(includes o109 p179)

(waiting o110)
(includes o110 p34)(includes o110 p94)(includes o110 p106)(includes o110 p157)(includes o110 p166)(includes o110 p170)(includes o110 p212)

(waiting o111)
(includes o111 p38)(includes o111 p80)(includes o111 p95)(includes o111 p118)(includes o111 p129)(includes o111 p145)

(waiting o112)
(includes o112 p53)(includes o112 p79)(includes o112 p89)(includes o112 p112)(includes o112 p136)(includes o112 p184)

(waiting o113)
(includes o113 p40)(includes o113 p47)(includes o113 p69)(includes o113 p74)(includes o113 p104)(includes o113 p115)

(waiting o114)
(includes o114 p136)

(waiting o115)
(includes o115 p64)(includes o115 p104)(includes o115 p111)(includes o115 p117)(includes o115 p133)

(waiting o116)
(includes o116 p13)(includes o116 p22)(includes o116 p45)(includes o116 p70)(includes o116 p81)(includes o116 p97)(includes o116 p107)(includes o116 p110)(includes o116 p126)(includes o116 p131)(includes o116 p133)

(waiting o117)
(includes o117 p106)(includes o117 p110)(includes o117 p119)(includes o117 p122)(includes o117 p147)(includes o117 p167)

(waiting o118)
(includes o118 p67)(includes o118 p79)(includes o118 p102)(includes o118 p105)(includes o118 p122)(includes o118 p167)(includes o118 p175)

(waiting o119)
(includes o119 p153)

(waiting o120)
(includes o120 p76)(includes o120 p103)(includes o120 p107)(includes o120 p112)(includes o120 p137)(includes o120 p153)(includes o120 p168)

(waiting o121)
(includes o121 p77)(includes o121 p80)(includes o121 p109)(includes o121 p134)(includes o121 p176)(includes o121 p203)

(waiting o122)
(includes o122 p8)(includes o122 p12)(includes o122 p62)(includes o122 p89)(includes o122 p95)(includes o122 p112)(includes o122 p114)(includes o122 p122)(includes o122 p145)(includes o122 p167)

(waiting o123)
(includes o123 p34)(includes o123 p38)(includes o123 p63)(includes o123 p77)(includes o123 p120)(includes o123 p157)

(waiting o124)
(includes o124 p27)(includes o124 p105)(includes o124 p106)(includes o124 p111)(includes o124 p115)(includes o124 p125)(includes o124 p126)(includes o124 p137)

(waiting o125)
(includes o125 p116)(includes o125 p119)(includes o125 p126)(includes o125 p141)

(waiting o126)
(includes o126 p32)(includes o126 p104)(includes o126 p185)

(waiting o127)
(includes o127 p94)(includes o127 p126)(includes o127 p171)(includes o127 p174)(includes o127 p192)(includes o127 p194)

(waiting o128)
(includes o128 p93)(includes o128 p118)(includes o128 p126)(includes o128 p133)(includes o128 p144)(includes o128 p151)(includes o128 p160)(includes o128 p187)(includes o128 p194)

(waiting o129)
(includes o129 p22)(includes o129 p81)(includes o129 p102)(includes o129 p114)(includes o129 p115)(includes o129 p124)(includes o129 p130)(includes o129 p145)(includes o129 p160)(includes o129 p162)(includes o129 p165)(includes o129 p178)(includes o129 p183)

(waiting o130)
(includes o130 p61)(includes o130 p62)(includes o130 p94)(includes o130 p104)(includes o130 p119)(includes o130 p132)(includes o130 p144)(includes o130 p152)(includes o130 p155)(includes o130 p157)(includes o130 p192)(includes o130 p202)(includes o130 p210)

(waiting o131)
(includes o131 p79)(includes o131 p99)(includes o131 p112)(includes o131 p136)

(waiting o132)
(includes o132 p113)(includes o132 p120)(includes o132 p133)(includes o132 p149)(includes o132 p166)(includes o132 p172)(includes o132 p177)(includes o132 p194)

(waiting o133)
(includes o133 p27)(includes o133 p69)(includes o133 p101)(includes o133 p106)(includes o133 p119)(includes o133 p153)(includes o133 p209)

(waiting o134)
(includes o134 p16)(includes o134 p39)(includes o134 p74)(includes o134 p110)(includes o134 p114)(includes o134 p131)(includes o134 p132)(includes o134 p137)(includes o134 p145)(includes o134 p151)(includes o134 p169)

(waiting o135)
(includes o135 p51)(includes o135 p101)(includes o135 p105)(includes o135 p108)(includes o135 p114)(includes o135 p130)(includes o135 p143)(includes o135 p169)(includes o135 p190)(includes o135 p210)

(waiting o136)
(includes o136 p22)(includes o136 p97)(includes o136 p110)(includes o136 p116)(includes o136 p140)(includes o136 p169)(includes o136 p211)

(waiting o137)
(includes o137 p80)(includes o137 p98)(includes o137 p100)(includes o137 p129)(includes o137 p163)(includes o137 p166)(includes o137 p172)(includes o137 p175)(includes o137 p177)(includes o137 p184)

(waiting o138)
(includes o138 p120)(includes o138 p126)(includes o138 p130)(includes o138 p136)(includes o138 p137)(includes o138 p193)(includes o138 p220)

(waiting o139)
(includes o139 p91)(includes o139 p97)(includes o139 p101)(includes o139 p142)(includes o139 p151)(includes o139 p155)(includes o139 p164)(includes o139 p182)

(waiting o140)
(includes o140 p85)(includes o140 p136)(includes o140 p142)(includes o140 p148)(includes o140 p163)(includes o140 p181)(includes o140 p196)

(waiting o141)
(includes o141 p139)(includes o141 p148)(includes o141 p152)(includes o141 p189)(includes o141 p204)

(waiting o142)
(includes o142 p8)(includes o142 p88)(includes o142 p89)(includes o142 p106)(includes o142 p112)(includes o142 p163)(includes o142 p177)(includes o142 p192)

(waiting o143)
(includes o143 p73)(includes o143 p133)(includes o143 p150)(includes o143 p153)(includes o143 p164)(includes o143 p180)(includes o143 p198)(includes o143 p211)

(waiting o144)
(includes o144 p6)(includes o144 p12)(includes o144 p106)(includes o144 p110)(includes o144 p117)(includes o144 p135)(includes o144 p138)(includes o144 p139)(includes o144 p155)(includes o144 p173)(includes o144 p200)

(waiting o145)
(includes o145 p49)(includes o145 p85)(includes o145 p95)(includes o145 p129)(includes o145 p199)(includes o145 p216)

(waiting o146)
(includes o146 p27)(includes o146 p45)(includes o146 p63)(includes o146 p79)(includes o146 p120)(includes o146 p171)(includes o146 p181)

(waiting o147)
(includes o147 p19)(includes o147 p107)(includes o147 p110)(includes o147 p111)(includes o147 p112)(includes o147 p122)(includes o147 p132)(includes o147 p136)(includes o147 p148)(includes o147 p172)(includes o147 p216)

(waiting o148)
(includes o148 p138)(includes o148 p146)(includes o148 p160)(includes o148 p186)(includes o148 p200)(includes o148 p201)

(waiting o149)
(includes o149 p31)(includes o149 p81)(includes o149 p184)(includes o149 p189)(includes o149 p197)(includes o149 p203)

(waiting o150)
(includes o150 p53)(includes o150 p89)(includes o150 p147)(includes o150 p159)(includes o150 p179)

(waiting o151)
(includes o151 p37)(includes o151 p109)(includes o151 p136)

(waiting o152)
(includes o152 p29)(includes o152 p87)(includes o152 p122)(includes o152 p139)(includes o152 p148)(includes o152 p166)(includes o152 p183)(includes o152 p199)(includes o152 p203)(includes o152 p204)

(waiting o153)
(includes o153 p67)(includes o153 p138)(includes o153 p148)(includes o153 p164)(includes o153 p167)(includes o153 p191)

(waiting o154)
(includes o154 p89)(includes o154 p101)(includes o154 p134)(includes o154 p145)(includes o154 p147)(includes o154 p151)(includes o154 p188)(includes o154 p208)(includes o154 p216)

(waiting o155)
(includes o155 p58)(includes o155 p109)(includes o155 p151)(includes o155 p165)(includes o155 p170)(includes o155 p195)

(waiting o156)
(includes o156 p44)(includes o156 p107)(includes o156 p140)(includes o156 p151)(includes o156 p170)(includes o156 p176)(includes o156 p182)(includes o156 p191)(includes o156 p204)

(waiting o157)
(includes o157 p1)(includes o157 p3)(includes o157 p40)(includes o157 p100)(includes o157 p122)(includes o157 p126)(includes o157 p159)(includes o157 p167)(includes o157 p168)(includes o157 p169)(includes o157 p194)(includes o157 p207)

(waiting o158)
(includes o158 p133)(includes o158 p144)(includes o158 p149)(includes o158 p166)(includes o158 p168)(includes o158 p173)(includes o158 p191)(includes o158 p197)(includes o158 p216)

(waiting o159)
(includes o159 p103)(includes o159 p108)(includes o159 p127)(includes o159 p128)(includes o159 p130)(includes o159 p131)(includes o159 p149)(includes o159 p179)(includes o159 p189)

(waiting o160)
(includes o160 p78)(includes o160 p134)(includes o160 p140)(includes o160 p142)(includes o160 p147)(includes o160 p167)(includes o160 p171)

(waiting o161)
(includes o161 p56)(includes o161 p126)(includes o161 p164)

(waiting o162)
(includes o162 p52)(includes o162 p125)(includes o162 p128)(includes o162 p137)(includes o162 p144)(includes o162 p146)(includes o162 p204)(includes o162 p212)

(waiting o163)
(includes o163 p125)(includes o163 p165)(includes o163 p177)(includes o163 p200)

(waiting o164)
(includes o164 p34)(includes o164 p67)(includes o164 p141)(includes o164 p162)(includes o164 p206)(includes o164 p214)

(waiting o165)
(includes o165 p57)(includes o165 p103)(includes o165 p133)(includes o165 p142)(includes o165 p149)(includes o165 p160)(includes o165 p173)(includes o165 p177)(includes o165 p195)(includes o165 p203)

(waiting o166)
(includes o166 p4)(includes o166 p64)(includes o166 p66)(includes o166 p111)(includes o166 p135)(includes o166 p140)(includes o166 p165)(includes o166 p171)(includes o166 p200)(includes o166 p212)

(waiting o167)
(includes o167 p153)(includes o167 p159)(includes o167 p164)(includes o167 p183)(includes o167 p199)(includes o167 p203)(includes o167 p216)

(waiting o168)
(includes o168 p18)(includes o168 p34)(includes o168 p39)(includes o168 p44)(includes o168 p76)(includes o168 p129)(includes o168 p135)(includes o168 p156)(includes o168 p157)(includes o168 p158)(includes o168 p187)(includes o168 p208)

(waiting o169)
(includes o169 p28)(includes o169 p99)(includes o169 p169)(includes o169 p205)

(waiting o170)
(includes o170 p40)(includes o170 p54)(includes o170 p144)(includes o170 p150)(includes o170 p167)(includes o170 p175)(includes o170 p206)(includes o170 p218)

(waiting o171)
(includes o171 p117)(includes o171 p127)(includes o171 p156)(includes o171 p166)(includes o171 p182)

(waiting o172)
(includes o172 p112)(includes o172 p135)(includes o172 p137)(includes o172 p150)(includes o172 p152)

(waiting o173)
(includes o173 p19)(includes o173 p34)(includes o173 p55)(includes o173 p73)(includes o173 p75)(includes o173 p130)(includes o173 p132)(includes o173 p174)(includes o173 p179)(includes o173 p206)

(waiting o174)
(includes o174 p135)(includes o174 p153)(includes o174 p204)

(waiting o175)
(includes o175 p6)(includes o175 p125)(includes o175 p137)(includes o175 p142)(includes o175 p163)(includes o175 p173)(includes o175 p182)(includes o175 p193)(includes o175 p203)(includes o175 p209)

(waiting o176)
(includes o176 p143)(includes o176 p164)(includes o176 p195)

(waiting o177)
(includes o177 p2)(includes o177 p150)(includes o177 p153)(includes o177 p169)(includes o177 p189)(includes o177 p196)

(waiting o178)
(includes o178 p53)(includes o178 p110)(includes o178 p152)(includes o178 p159)(includes o178 p164)(includes o178 p174)(includes o178 p187)(includes o178 p192)(includes o178 p210)

(waiting o179)
(includes o179 p152)(includes o179 p170)(includes o179 p180)(includes o179 p204)

(waiting o180)
(includes o180 p68)(includes o180 p149)(includes o180 p151)(includes o180 p167)(includes o180 p209)(includes o180 p213)

(waiting o181)
(includes o181 p1)(includes o181 p70)(includes o181 p87)(includes o181 p129)(includes o181 p130)(includes o181 p156)

(waiting o182)
(includes o182 p108)(includes o182 p144)(includes o182 p150)(includes o182 p166)(includes o182 p174)(includes o182 p176)(includes o182 p194)(includes o182 p215)

(waiting o183)
(includes o183 p144)(includes o183 p170)(includes o183 p213)(includes o183 p221)

(waiting o184)
(includes o184 p9)(includes o184 p123)(includes o184 p161)(includes o184 p170)(includes o184 p181)(includes o184 p194)(includes o184 p203)(includes o184 p212)

(waiting o185)
(includes o185 p29)(includes o185 p73)(includes o185 p153)(includes o185 p162)(includes o185 p166)(includes o185 p186)(includes o185 p205)

(waiting o186)
(includes o186 p134)(includes o186 p200)(includes o186 p221)

(waiting o187)
(includes o187 p97)(includes o187 p126)(includes o187 p156)(includes o187 p157)(includes o187 p166)(includes o187 p184)(includes o187 p195)

(waiting o188)
(includes o188 p4)(includes o188 p97)(includes o188 p108)(includes o188 p150)(includes o188 p165)(includes o188 p174)

(waiting o189)
(includes o189 p75)(includes o189 p140)(includes o189 p154)(includes o189 p158)(includes o189 p172)(includes o189 p180)(includes o189 p184)(includes o189 p185)(includes o189 p194)(includes o189 p197)(includes o189 p209)

(waiting o190)
(includes o190 p5)(includes o190 p17)(includes o190 p78)(includes o190 p94)(includes o190 p156)(includes o190 p161)(includes o190 p187)(includes o190 p192)(includes o190 p201)(includes o190 p202)(includes o190 p209)(includes o190 p215)(includes o190 p219)

(waiting o191)
(includes o191 p32)(includes o191 p53)(includes o191 p97)(includes o191 p196)(includes o191 p202)(includes o191 p221)

(waiting o192)
(includes o192 p169)(includes o192 p189)(includes o192 p216)(includes o192 p221)

(waiting o193)
(includes o193 p44)(includes o193 p67)(includes o193 p88)(includes o193 p140)(includes o193 p142)(includes o193 p153)(includes o193 p154)(includes o193 p161)(includes o193 p180)(includes o193 p185)(includes o193 p195)(includes o193 p198)(includes o193 p205)

(waiting o194)
(includes o194 p20)(includes o194 p86)(includes o194 p99)(includes o194 p160)(includes o194 p202)(includes o194 p204)(includes o194 p220)

(waiting o195)
(includes o195 p124)(includes o195 p135)(includes o195 p170)(includes o195 p177)

(waiting o196)
(includes o196 p149)(includes o196 p155)(includes o196 p156)(includes o196 p169)(includes o196 p173)(includes o196 p176)(includes o196 p195)(includes o196 p202)(includes o196 p204)

(waiting o197)
(includes o197 p47)(includes o197 p134)(includes o197 p157)(includes o197 p173)(includes o197 p190)(includes o197 p205)(includes o197 p213)(includes o197 p220)

(waiting o198)
(includes o198 p103)(includes o198 p171)(includes o198 p181)(includes o198 p204)(includes o198 p206)(includes o198 p214)

(waiting o199)
(includes o199 p177)(includes o199 p197)

(waiting o200)
(includes o200 p10)(includes o200 p134)(includes o200 p168)(includes o200 p179)(includes o200 p180)(includes o200 p202)(includes o200 p207)

(waiting o201)
(includes o201 p36)(includes o201 p58)(includes o201 p83)(includes o201 p109)(includes o201 p158)(includes o201 p182)

(waiting o202)
(includes o202 p168)(includes o202 p180)(includes o202 p200)(includes o202 p216)(includes o202 p217)

(waiting o203)
(includes o203 p5)(includes o203 p57)(includes o203 p154)(includes o203 p220)

(waiting o204)
(includes o204 p54)(includes o204 p165)(includes o204 p179)(includes o204 p193)(includes o204 p199)(includes o204 p204)

(waiting o205)
(includes o205 p125)(includes o205 p169)(includes o205 p195)(includes o205 p208)(includes o205 p212)

(waiting o206)
(includes o206 p189)(includes o206 p213)(includes o206 p214)(includes o206 p216)

(waiting o207)
(includes o207 p110)(includes o207 p187)

(waiting o208)
(includes o208 p89)(includes o208 p138)(includes o208 p162)(includes o208 p189)(includes o208 p191)(includes o208 p219)

(waiting o209)
(includes o209 p21)(includes o209 p161)(includes o209 p190)

(waiting o210)
(includes o210 p141)(includes o210 p195)(includes o210 p196)(includes o210 p204)

(waiting o211)
(includes o211 p19)(includes o211 p29)(includes o211 p41)(includes o211 p148)(includes o211 p162)(includes o211 p173)(includes o211 p176)(includes o211 p190)(includes o211 p211)

(waiting o212)
(includes o212 p22)(includes o212 p75)(includes o212 p157)(includes o212 p182)(includes o212 p207)

(waiting o213)
(includes o213 p52)(includes o213 p176)(includes o213 p185)(includes o213 p213)(includes o213 p221)

(waiting o214)
(includes o214 p136)(includes o214 p171)(includes o214 p173)(includes o214 p212)

(waiting o215)
(includes o215 p173)(includes o215 p198)(includes o215 p203)(includes o215 p213)

(waiting o216)
(includes o216 p37)(includes o216 p40)(includes o216 p70)(includes o216 p176)(includes o216 p200)(includes o216 p214)

(waiting o217)
(includes o217 p178)(includes o217 p181)(includes o217 p185)(includes o217 p193)(includes o217 p202)(includes o217 p205)

(waiting o218)
(includes o218 p32)(includes o218 p128)(includes o218 p130)(includes o218 p199)(includes o218 p200)(includes o218 p210)

(waiting o219)
(includes o219 p36)(includes o219 p193)(includes o219 p201)

(waiting o220)
(includes o220 p79)(includes o220 p139)(includes o220 p212)

(waiting o221)
(includes o221 p174)(includes o221 p186)(includes o221 p198)(includes o221 p213)(includes o221 p215)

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
))
(:metric minimize (total-cost))

)

