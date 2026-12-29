(define (problem os)
(:domain openstacks-sequencedstrips-nonADL)
(:objects
n0 n1 n2 n3 n4 n5 n6 n7 n8 n9 n10 n11 n12 n13 n14 n15 n16 n17 n18 n19 n20 n21 n22 n23 n24 n25 n26 n27 n28 n29 n30 n31 n32 n33 n34 n35 n36 n37 n38 n39 n40 n41 n42 n43 n44 n45 n46 n47 n48 n49 n50 n51 n52 n53 n54 n55 n56 n57 n58 n59 n60 n61 n62 n63 n64 n65 n66 n67 n68 n69 n70 n71 n72 n73 n74 n75 n76 n77 n78 n79 n80 n81 n82 n83 n84 n85 n86 n87 n88 n89 n90 n91 n92 n93 n94 n95 n96 n97 n98 n99 n100 n101 n102 n103 n104 n105 n106 n107 n108 n109 n110 n111 n112 n113 n114 n115 n116 n117 n118 n119 n120 n121 n122 n123 n124 n125 n126 n127 n128 n129 n130 n131 n132 n133 n134 n135 n136 n137 n138 n139 n140 n141 n142 n143 n144 n145 n146 n147 n148 n149 n150 n151 n152 n153 n154 n155 n156 n157 n158 n159 n160 n161 n162 n163 n164 n165 n166 n167 n168 n169 n170 n171 n172 n173 n174 n175 n176 n177 n178 n179 n180 n181 n182 n183 n184 n185  - count
)

(:init
(next-count n0 n1) (next-count n1 n2) (next-count n2 n3) (next-count n3 n4) (next-count n4 n5) (next-count n5 n6) (next-count n6 n7) (next-count n7 n8) (next-count n8 n9) (next-count n9 n10) (next-count n10 n11) (next-count n11 n12) (next-count n12 n13) (next-count n13 n14) (next-count n14 n15) (next-count n15 n16) (next-count n16 n17) (next-count n17 n18) (next-count n18 n19) (next-count n19 n20) (next-count n20 n21) (next-count n21 n22) (next-count n22 n23) (next-count n23 n24) (next-count n24 n25) (next-count n25 n26) (next-count n26 n27) (next-count n27 n28) (next-count n28 n29) (next-count n29 n30) (next-count n30 n31) (next-count n31 n32) (next-count n32 n33) (next-count n33 n34) (next-count n34 n35) (next-count n35 n36) (next-count n36 n37) (next-count n37 n38) (next-count n38 n39) (next-count n39 n40) (next-count n40 n41) (next-count n41 n42) (next-count n42 n43) (next-count n43 n44) (next-count n44 n45) (next-count n45 n46) (next-count n46 n47) (next-count n47 n48) (next-count n48 n49) (next-count n49 n50) (next-count n50 n51) (next-count n51 n52) (next-count n52 n53) (next-count n53 n54) (next-count n54 n55) (next-count n55 n56) (next-count n56 n57) (next-count n57 n58) (next-count n58 n59) (next-count n59 n60) (next-count n60 n61) (next-count n61 n62) (next-count n62 n63) (next-count n63 n64) (next-count n64 n65) (next-count n65 n66) (next-count n66 n67) (next-count n67 n68) (next-count n68 n69) (next-count n69 n70) (next-count n70 n71) (next-count n71 n72) (next-count n72 n73) (next-count n73 n74) (next-count n74 n75) (next-count n75 n76) (next-count n76 n77) (next-count n77 n78) (next-count n78 n79) (next-count n79 n80) (next-count n80 n81) (next-count n81 n82) (next-count n82 n83) (next-count n83 n84) (next-count n84 n85) (next-count n85 n86) (next-count n86 n87) (next-count n87 n88) (next-count n88 n89) (next-count n89 n90) (next-count n90 n91) (next-count n91 n92) (next-count n92 n93) (next-count n93 n94) (next-count n94 n95) (next-count n95 n96) (next-count n96 n97) (next-count n97 n98) (next-count n98 n99) (next-count n99 n100) (next-count n100 n101) (next-count n101 n102) (next-count n102 n103) (next-count n103 n104) (next-count n104 n105) (next-count n105 n106) (next-count n106 n107) (next-count n107 n108) (next-count n108 n109) (next-count n109 n110) (next-count n110 n111) (next-count n111 n112) (next-count n112 n113) (next-count n113 n114) (next-count n114 n115) (next-count n115 n116) (next-count n116 n117) (next-count n117 n118) (next-count n118 n119) (next-count n119 n120) (next-count n120 n121) (next-count n121 n122) (next-count n122 n123) (next-count n123 n124) (next-count n124 n125) (next-count n125 n126) (next-count n126 n127) (next-count n127 n128) (next-count n128 n129) (next-count n129 n130) (next-count n130 n131) (next-count n131 n132) (next-count n132 n133) (next-count n133 n134) (next-count n134 n135) (next-count n135 n136) (next-count n136 n137) (next-count n137 n138) (next-count n138 n139) (next-count n139 n140) (next-count n140 n141) (next-count n141 n142) (next-count n142 n143) (next-count n143 n144) (next-count n144 n145) (next-count n145 n146) (next-count n146 n147) (next-count n147 n148) (next-count n148 n149) (next-count n149 n150) (next-count n150 n151) (next-count n151 n152) (next-count n152 n153) (next-count n153 n154) (next-count n154 n155) (next-count n155 n156) (next-count n156 n157) (next-count n157 n158) (next-count n158 n159) (next-count n159 n160) (next-count n160 n161) (next-count n161 n162) (next-count n162 n163) (next-count n163 n164) (next-count n164 n165) (next-count n165 n166) (next-count n166 n167) (next-count n167 n168) (next-count n168 n169) (next-count n169 n170) (next-count n170 n171) (next-count n171 n172) (next-count n172 n173) (next-count n173 n174) (next-count n174 n175) (next-count n175 n176) (next-count n176 n177) (next-count n177 n178) (next-count n178 n179) (next-count n179 n180) (next-count n180 n181) (next-count n181 n182) (next-count n182 n183) (next-count n183 n184) (next-count n184 n185) 
(stacks-avail n0)

(waiting o1)
(includes o1 p6)(includes o1 p7)(includes o1 p17)

(waiting o2)
(includes o2 p8)(includes o2 p13)(includes o2 p29)(includes o2 p168)

(waiting o3)
(includes o3 p15)(includes o3 p16)(includes o3 p28)(includes o3 p107)(includes o3 p142)(includes o3 p174)

(waiting o4)
(includes o4 p8)(includes o4 p24)(includes o4 p73)(includes o4 p141)(includes o4 p168)

(waiting o5)
(includes o5 p3)(includes o5 p12)(includes o5 p53)

(waiting o6)
(includes o6 p5)(includes o6 p12)(includes o6 p14)(includes o6 p29)(includes o6 p43)(includes o6 p52)(includes o6 p55)(includes o6 p134)

(waiting o7)
(includes o7 p19)(includes o7 p27)(includes o7 p33)(includes o7 p42)(includes o7 p59)(includes o7 p156)(includes o7 p163)(includes o7 p175)

(waiting o8)
(includes o8 p15)(includes o8 p57)(includes o8 p65)(includes o8 p112)(includes o8 p117)(includes o8 p123)

(waiting o9)
(includes o9 p12)(includes o9 p16)(includes o9 p41)(includes o9 p52)(includes o9 p69)

(waiting o10)
(includes o10 p2)(includes o10 p13)(includes o10 p14)(includes o10 p28)(includes o10 p161)(includes o10 p183)

(waiting o11)
(includes o11 p11)(includes o11 p15)(includes o11 p25)(includes o11 p67)(includes o11 p142)(includes o11 p178)

(waiting o12)
(includes o12 p6)(includes o12 p35)(includes o12 p111)(includes o12 p112)(includes o12 p120)(includes o12 p134)

(waiting o13)
(includes o13 p12)(includes o13 p37)(includes o13 p40)(includes o13 p75)(includes o13 p181)

(waiting o14)
(includes o14 p4)(includes o14 p28)(includes o14 p66)(includes o14 p101)

(waiting o15)
(includes o15 p19)(includes o15 p31)(includes o15 p33)(includes o15 p59)(includes o15 p185)

(waiting o16)
(includes o16 p8)(includes o16 p34)(includes o16 p49)(includes o16 p60)(includes o16 p62)(includes o16 p97)(includes o16 p146)

(waiting o17)
(includes o17 p13)(includes o17 p23)(includes o17 p47)(includes o17 p62)(includes o17 p127)(includes o17 p163)

(waiting o18)
(includes o18 p3)(includes o18 p11)(includes o18 p14)(includes o18 p19)(includes o18 p31)(includes o18 p42)(includes o18 p71)

(waiting o19)
(includes o19 p32)(includes o19 p57)(includes o19 p73)

(waiting o20)
(includes o20 p30)(includes o20 p37)(includes o20 p42)(includes o20 p52)(includes o20 p64)

(waiting o21)
(includes o21 p1)(includes o21 p4)(includes o21 p17)(includes o21 p66)(includes o21 p117)

(waiting o22)
(includes o22 p19)(includes o22 p23)

(waiting o23)
(includes o23 p12)(includes o23 p36)(includes o23 p40)(includes o23 p45)(includes o23 p96)(includes o23 p142)

(waiting o24)
(includes o24 p2)(includes o24 p22)(includes o24 p23)(includes o24 p63)

(waiting o25)
(includes o25 p4)(includes o25 p6)(includes o25 p12)(includes o25 p23)(includes o25 p30)(includes o25 p42)(includes o25 p43)(includes o25 p51)(includes o25 p81)(includes o25 p172)

(waiting o26)
(includes o26 p12)(includes o26 p16)(includes o26 p18)(includes o26 p26)(includes o26 p35)(includes o26 p52)(includes o26 p59)(includes o26 p136)

(waiting o27)
(includes o27 p11)(includes o27 p23)(includes o27 p25)(includes o27 p28)(includes o27 p36)(includes o27 p43)(includes o27 p49)(includes o27 p132)

(waiting o28)
(includes o28 p11)(includes o28 p18)(includes o28 p36)(includes o28 p68)(includes o28 p157)

(waiting o29)
(includes o29 p2)(includes o29 p3)(includes o29 p18)(includes o29 p24)(includes o29 p27)(includes o29 p29)(includes o29 p52)(includes o29 p112)

(waiting o30)
(includes o30 p9)(includes o30 p15)(includes o30 p30)(includes o30 p33)(includes o30 p37)(includes o30 p47)(includes o30 p67)(includes o30 p72)

(waiting o31)
(includes o31 p17)(includes o31 p56)(includes o31 p60)(includes o31 p68)(includes o31 p144)(includes o31 p184)

(waiting o32)
(includes o32 p14)(includes o32 p33)(includes o32 p55)(includes o32 p57)(includes o32 p147)

(waiting o33)
(includes o33 p5)(includes o33 p10)(includes o33 p20)(includes o33 p25)(includes o33 p30)(includes o33 p33)(includes o33 p37)(includes o33 p41)(includes o33 p45)(includes o33 p166)

(waiting o34)
(includes o34 p5)(includes o34 p8)(includes o34 p14)(includes o34 p21)(includes o34 p37)(includes o34 p51)(includes o34 p60)(includes o34 p63)(includes o34 p94)(includes o34 p168)

(waiting o35)
(includes o35 p55)(includes o35 p57)(includes o35 p91)

(waiting o36)
(includes o36 p4)(includes o36 p19)(includes o36 p23)(includes o36 p32)(includes o36 p39)(includes o36 p46)(includes o36 p48)(includes o36 p90)

(waiting o37)
(includes o37 p27)(includes o37 p38)(includes o37 p53)(includes o37 p63)(includes o37 p136)(includes o37 p137)

(waiting o38)
(includes o38 p23)(includes o38 p28)(includes o38 p42)(includes o38 p49)(includes o38 p51)(includes o38 p55)

(waiting o39)
(includes o39 p19)(includes o39 p20)(includes o39 p35)(includes o39 p37)(includes o39 p55)(includes o39 p63)(includes o39 p66)(includes o39 p90)(includes o39 p91)(includes o39 p179)

(waiting o40)
(includes o40 p40)(includes o40 p72)(includes o40 p124)

(waiting o41)
(includes o41 p2)(includes o41 p18)(includes o41 p60)(includes o41 p98)(includes o41 p124)(includes o41 p153)

(waiting o42)
(includes o42 p15)(includes o42 p20)(includes o42 p59)(includes o42 p77)(includes o42 p81)(includes o42 p94)(includes o42 p122)

(waiting o43)
(includes o43 p27)(includes o43 p43)(includes o43 p61)(includes o43 p62)(includes o43 p78)(includes o43 p115)

(waiting o44)
(includes o44 p32)(includes o44 p38)(includes o44 p52)(includes o44 p63)(includes o44 p84)(includes o44 p92)(includes o44 p102)

(waiting o45)
(includes o45 p12)(includes o45 p40)(includes o45 p61)(includes o45 p62)

(waiting o46)
(includes o46 p15)(includes o46 p20)(includes o46 p46)(includes o46 p47)(includes o46 p54)(includes o46 p59)(includes o46 p82)(includes o46 p84)(includes o46 p161)

(waiting o47)
(includes o47 p16)(includes o47 p28)(includes o47 p41)(includes o47 p47)(includes o47 p56)(includes o47 p63)

(waiting o48)
(includes o48 p4)(includes o48 p26)(includes o48 p28)(includes o48 p32)(includes o48 p33)(includes o48 p36)(includes o48 p43)(includes o48 p52)(includes o48 p58)(includes o48 p60)(includes o48 p69)(includes o48 p130)

(waiting o49)
(includes o49 p12)(includes o49 p36)(includes o49 p48)(includes o49 p74)(includes o49 p76)

(waiting o50)
(includes o50 p13)(includes o50 p45)(includes o50 p48)(includes o50 p79)(includes o50 p87)

(waiting o51)
(includes o51 p39)(includes o51 p41)(includes o51 p50)

(waiting o52)
(includes o52 p30)(includes o52 p44)(includes o52 p74)(includes o52 p152)

(waiting o53)
(includes o53 p66)(includes o53 p78)(includes o53 p97)(includes o53 p132)

(waiting o54)
(includes o54 p25)(includes o54 p76)(includes o54 p95)

(waiting o55)
(includes o55 p64)(includes o55 p175)

(waiting o56)
(includes o56 p20)(includes o56 p27)(includes o56 p30)(includes o56 p57)(includes o56 p94)(includes o56 p161)

(waiting o57)
(includes o57 p11)(includes o57 p46)(includes o57 p53)(includes o57 p59)(includes o57 p62)

(waiting o58)
(includes o58 p12)(includes o58 p37)(includes o58 p47)(includes o58 p50)(includes o58 p56)(includes o58 p60)(includes o58 p66)(includes o58 p69)

(waiting o59)
(includes o59 p18)(includes o59 p24)(includes o59 p25)(includes o59 p31)(includes o59 p40)(includes o59 p66)(includes o59 p93)(includes o59 p96)(includes o59 p163)(includes o59 p178)

(waiting o60)
(includes o60 p11)(includes o60 p38)(includes o60 p68)(includes o60 p80)(includes o60 p85)(includes o60 p93)

(waiting o61)
(includes o61 p40)(includes o61 p67)

(waiting o62)
(includes o62 p18)(includes o62 p42)(includes o62 p43)(includes o62 p44)(includes o62 p60)(includes o62 p91)(includes o62 p117)

(waiting o63)
(includes o63 p4)(includes o63 p17)(includes o63 p20)(includes o63 p23)(includes o63 p26)(includes o63 p43)(includes o63 p60)(includes o63 p86)(includes o63 p109)

(waiting o64)
(includes o64 p15)(includes o64 p57)(includes o64 p68)(includes o64 p76)(includes o64 p89)(includes o64 p114)

(waiting o65)
(includes o65 p69)(includes o65 p77)(includes o65 p83)(includes o65 p98)(includes o65 p100)(includes o65 p103)(includes o65 p126)(includes o65 p129)

(waiting o66)
(includes o66 p36)(includes o66 p60)(includes o66 p66)(includes o66 p131)

(waiting o67)
(includes o67 p37)(includes o67 p53)(includes o67 p56)(includes o67 p58)(includes o67 p66)(includes o67 p81)

(waiting o68)
(includes o68 p18)(includes o68 p32)(includes o68 p53)(includes o68 p63)(includes o68 p64)(includes o68 p68)(includes o68 p79)(includes o68 p108)

(waiting o69)
(includes o69 p20)(includes o69 p54)(includes o69 p97)(includes o69 p118)(includes o69 p139)

(waiting o70)
(includes o70 p59)(includes o70 p90)

(waiting o71)
(includes o71 p34)(includes o71 p41)(includes o71 p50)(includes o71 p52)(includes o71 p85)(includes o71 p86)(includes o71 p104)

(waiting o72)
(includes o72 p12)(includes o72 p19)(includes o72 p43)(includes o72 p58)(includes o72 p85)

(waiting o73)
(includes o73 p38)(includes o73 p45)(includes o73 p71)(includes o73 p120)(includes o73 p182)

(waiting o74)
(includes o74 p60)(includes o74 p77)(includes o74 p103)(includes o74 p106)(includes o74 p108)(includes o74 p109)

(waiting o75)
(includes o75 p28)(includes o75 p41)(includes o75 p59)(includes o75 p64)(includes o75 p68)(includes o75 p85)(includes o75 p98)(includes o75 p103)(includes o75 p115)(includes o75 p132)(includes o75 p164)

(waiting o76)
(includes o76 p3)(includes o76 p13)(includes o76 p49)(includes o76 p59)(includes o76 p64)(includes o76 p82)(includes o76 p84)(includes o76 p92)(includes o76 p134)

(waiting o77)
(includes o77 p54)(includes o77 p86)(includes o77 p128)

(waiting o78)
(includes o78 p45)(includes o78 p69)(includes o78 p76)(includes o78 p102)(includes o78 p113)(includes o78 p117)(includes o78 p125)(includes o78 p171)

(waiting o79)
(includes o79 p7)(includes o79 p29)(includes o79 p53)(includes o79 p77)(includes o79 p93)(includes o79 p114)

(waiting o80)
(includes o80 p51)(includes o80 p71)

(waiting o81)
(includes o81 p81)(includes o81 p94)(includes o81 p102)(includes o81 p105)(includes o81 p113)

(waiting o82)
(includes o82 p21)(includes o82 p81)(includes o82 p107)(includes o82 p108)(includes o82 p110)(includes o82 p117)

(waiting o83)
(includes o83 p43)(includes o83 p94)(includes o83 p114)(includes o83 p120)(includes o83 p128)

(waiting o84)
(includes o84 p61)(includes o84 p67)(includes o84 p73)(includes o84 p74)(includes o84 p78)(includes o84 p88)(includes o84 p91)(includes o84 p133)

(waiting o85)
(includes o85 p61)(includes o85 p90)(includes o85 p106)(includes o85 p111)(includes o85 p121)(includes o85 p151)

(waiting o86)
(includes o86 p128)

(waiting o87)
(includes o87 p47)(includes o87 p54)(includes o87 p75)(includes o87 p91)(includes o87 p123)

(waiting o88)
(includes o88 p26)(includes o88 p31)(includes o88 p55)(includes o88 p84)(includes o88 p88)(includes o88 p94)(includes o88 p108)(includes o88 p128)(includes o88 p143)

(waiting o89)
(includes o89 p13)(includes o89 p48)(includes o89 p73)(includes o89 p82)(includes o89 p87)(includes o89 p93)(includes o89 p121)(includes o89 p158)(includes o89 p176)

(waiting o90)
(includes o90 p56)(includes o90 p59)(includes o90 p68)(includes o90 p109)(includes o90 p127)(includes o90 p142)

(waiting o91)
(includes o91 p12)(includes o91 p26)(includes o91 p78)(includes o91 p82)

(waiting o92)
(includes o92 p12)(includes o92 p73)(includes o92 p91)(includes o92 p100)(includes o92 p106)(includes o92 p112)(includes o92 p119)(includes o92 p124)

(waiting o93)
(includes o93 p39)(includes o93 p53)(includes o93 p56)(includes o93 p61)(includes o93 p67)(includes o93 p72)(includes o93 p85)(includes o93 p120)(includes o93 p135)(includes o93 p140)(includes o93 p149)(includes o93 p181)

(waiting o94)
(includes o94 p57)(includes o94 p61)(includes o94 p113)(includes o94 p115)(includes o94 p136)(includes o94 p154)

(waiting o95)
(includes o95 p41)(includes o95 p63)(includes o95 p68)(includes o95 p122)

(waiting o96)
(includes o96 p11)(includes o96 p66)(includes o96 p84)(includes o96 p85)(includes o96 p104)

(waiting o97)
(includes o97 p70)(includes o97 p87)(includes o97 p107)(includes o97 p131)

(waiting o98)
(includes o98 p36)(includes o98 p65)(includes o98 p79)(includes o98 p80)(includes o98 p85)(includes o98 p120)(includes o98 p131)(includes o98 p132)

(waiting o99)
(includes o99 p38)(includes o99 p59)(includes o99 p104)(includes o99 p115)(includes o99 p172)

(waiting o100)
(includes o100 p96)(includes o100 p105)(includes o100 p113)(includes o100 p134)(includes o100 p155)

(waiting o101)
(includes o101 p7)(includes o101 p43)(includes o101 p57)(includes o101 p78)(includes o101 p93)(includes o101 p150)

(waiting o102)
(includes o102 p21)(includes o102 p91)(includes o102 p101)(includes o102 p113)(includes o102 p116)(includes o102 p137)(includes o102 p162)

(waiting o103)
(includes o103 p44)(includes o103 p57)(includes o103 p70)(includes o103 p72)(includes o103 p80)(includes o103 p84)(includes o103 p93)(includes o103 p102)(includes o103 p108)(includes o103 p110)(includes o103 p117)(includes o103 p154)

(waiting o104)
(includes o104 p107)(includes o104 p117)(includes o104 p118)(includes o104 p119)(includes o104 p121)(includes o104 p131)(includes o104 p143)(includes o104 p150)

(waiting o105)
(includes o105 p62)(includes o105 p83)(includes o105 p85)(includes o105 p104)(includes o105 p117)(includes o105 p123)(includes o105 p126)(includes o105 p131)(includes o105 p144)

(waiting o106)
(includes o106 p76)(includes o106 p114)(includes o106 p115)(includes o106 p122)(includes o106 p130)

(waiting o107)
(includes o107 p47)(includes o107 p80)(includes o107 p94)(includes o107 p96)(includes o107 p160)

(waiting o108)
(includes o108 p57)(includes o108 p58)(includes o108 p74)(includes o108 p98)(includes o108 p99)(includes o108 p106)(includes o108 p107)(includes o108 p136)

(waiting o109)
(includes o109 p99)(includes o109 p102)(includes o109 p105)(includes o109 p106)(includes o109 p119)(includes o109 p126)(includes o109 p156)(includes o109 p163)

(waiting o110)
(includes o110 p5)(includes o110 p59)(includes o110 p102)(includes o110 p118)

(waiting o111)
(includes o111 p55)(includes o111 p150)(includes o111 p157)(includes o111 p161)(includes o111 p175)

(waiting o112)
(includes o112 p26)(includes o112 p75)(includes o112 p106)(includes o112 p118)(includes o112 p119)(includes o112 p136)(includes o112 p156)

(waiting o113)
(includes o113 p29)(includes o113 p64)(includes o113 p99)(includes o113 p106)

(waiting o114)
(includes o114 p16)(includes o114 p30)(includes o114 p102)(includes o114 p105)(includes o114 p109)(includes o114 p119)(includes o114 p120)

(waiting o115)
(includes o115 p90)(includes o115 p98)(includes o115 p99)(includes o115 p115)(includes o115 p133)(includes o115 p134)(includes o115 p137)(includes o115 p147)(includes o115 p168)

(waiting o116)
(includes o116 p31)(includes o116 p58)(includes o116 p86)(includes o116 p124)(includes o116 p128)(includes o116 p159)

(waiting o117)
(includes o117 p22)(includes o117 p68)(includes o117 p79)(includes o117 p97)(includes o117 p99)(includes o117 p121)(includes o117 p123)(includes o117 p145)

(waiting o118)
(includes o118 p36)(includes o118 p43)(includes o118 p95)(includes o118 p106)(includes o118 p115)(includes o118 p128)(includes o118 p132)(includes o118 p137)(includes o118 p142)(includes o118 p146)

(waiting o119)
(includes o119 p4)(includes o119 p40)(includes o119 p95)(includes o119 p107)(includes o119 p120)(includes o119 p123)(includes o119 p157)

(waiting o120)
(includes o120 p59)(includes o120 p65)(includes o120 p82)(includes o120 p128)(includes o120 p135)

(waiting o121)
(includes o121 p21)(includes o121 p84)(includes o121 p93)(includes o121 p113)(includes o121 p118)(includes o121 p131)(includes o121 p136)

(waiting o122)
(includes o122 p11)(includes o122 p87)(includes o122 p98)(includes o122 p103)(includes o122 p135)(includes o122 p140)

(waiting o123)
(includes o123 p102)(includes o123 p110)(includes o123 p112)(includes o123 p117)(includes o123 p121)(includes o123 p128)(includes o123 p138)(includes o123 p148)

(waiting o124)
(includes o124 p44)(includes o124 p87)(includes o124 p128)(includes o124 p155)

(waiting o125)
(includes o125 p79)(includes o125 p99)(includes o125 p101)(includes o125 p116)(includes o125 p131)(includes o125 p135)

(waiting o126)
(includes o126 p90)(includes o126 p113)(includes o126 p119)(includes o126 p122)(includes o126 p127)(includes o126 p131)

(waiting o127)
(includes o127 p82)(includes o127 p92)(includes o127 p111)(includes o127 p119)(includes o127 p123)(includes o127 p124)(includes o127 p132)(includes o127 p156)(includes o127 p163)

(waiting o128)
(includes o128 p11)(includes o128 p106)(includes o128 p131)(includes o128 p138)(includes o128 p164)

(waiting o129)
(includes o129 p51)(includes o129 p75)(includes o129 p99)(includes o129 p103)(includes o129 p111)(includes o129 p131)(includes o129 p138)(includes o129 p171)

(waiting o130)
(includes o130 p47)(includes o130 p92)(includes o130 p97)(includes o130 p107)(includes o130 p109)(includes o130 p124)

(waiting o131)
(includes o131 p92)(includes o131 p95)(includes o131 p104)(includes o131 p111)(includes o131 p114)(includes o131 p119)(includes o131 p125)(includes o131 p134)(includes o131 p145)(includes o131 p167)(includes o131 p168)

(waiting o132)
(includes o132 p109)(includes o132 p127)(includes o132 p143)(includes o132 p145)(includes o132 p181)

(waiting o133)
(includes o133 p99)(includes o133 p120)(includes o133 p165)

(waiting o134)
(includes o134 p117)(includes o134 p118)(includes o134 p128)(includes o134 p129)(includes o134 p148)(includes o134 p151)(includes o134 p152)(includes o134 p153)(includes o134 p172)(includes o134 p179)

(waiting o135)
(includes o135 p16)(includes o135 p117)(includes o135 p149)(includes o135 p150)(includes o135 p153)

(waiting o136)
(includes o136 p91)(includes o136 p114)(includes o136 p119)(includes o136 p146)

(waiting o137)
(includes o137 p97)(includes o137 p119)(includes o137 p129)(includes o137 p148)(includes o137 p152)(includes o137 p157)

(waiting o138)
(includes o138 p108)(includes o138 p115)(includes o138 p128)(includes o138 p177)

(waiting o139)
(includes o139 p13)(includes o139 p92)(includes o139 p107)(includes o139 p135)(includes o139 p136)(includes o139 p154)(includes o139 p158)

(waiting o140)
(includes o140 p22)(includes o140 p70)(includes o140 p121)(includes o140 p126)(includes o140 p149)(includes o140 p151)

(waiting o141)
(includes o141 p109)(includes o141 p132)(includes o141 p139)(includes o141 p145)(includes o141 p148)(includes o141 p151)

(waiting o142)
(includes o142 p108)(includes o142 p114)(includes o142 p120)(includes o142 p134)(includes o142 p140)(includes o142 p155)(includes o142 p157)(includes o142 p159)(includes o142 p166)(includes o142 p181)

(waiting o143)
(includes o143 p79)(includes o143 p126)(includes o143 p143)

(waiting o144)
(includes o144 p53)(includes o144 p111)(includes o144 p117)(includes o144 p131)(includes o144 p142)(includes o144 p155)(includes o144 p158)

(waiting o145)
(includes o145 p99)(includes o145 p131)(includes o145 p149)

(waiting o146)
(includes o146 p149)

(waiting o147)
(includes o147 p51)(includes o147 p82)(includes o147 p137)(includes o147 p140)(includes o147 p141)(includes o147 p142)(includes o147 p150)(includes o147 p152)(includes o147 p162)(includes o147 p172)

(waiting o148)
(includes o148 p149)(includes o148 p156)(includes o148 p166)(includes o148 p172)(includes o148 p180)

(waiting o149)
(includes o149 p65)(includes o149 p83)(includes o149 p102)(includes o149 p131)(includes o149 p145)(includes o149 p161)(includes o149 p170)

(waiting o150)
(includes o150 p52)(includes o150 p95)(includes o150 p110)(includes o150 p129)(includes o150 p167)

(waiting o151)
(includes o151 p18)(includes o151 p123)(includes o151 p146)(includes o151 p177)(includes o151 p185)

(waiting o152)
(includes o152 p9)(includes o152 p56)(includes o152 p95)(includes o152 p99)(includes o152 p120)(includes o152 p156)

(waiting o153)
(includes o153 p40)(includes o153 p68)(includes o153 p117)(includes o153 p147)(includes o153 p155)(includes o153 p174)

(waiting o154)
(includes o154 p10)(includes o154 p42)(includes o154 p79)(includes o154 p109)(includes o154 p120)(includes o154 p131)(includes o154 p140)(includes o154 p151)(includes o154 p162)(includes o154 p183)

(waiting o155)
(includes o155 p103)(includes o155 p112)(includes o155 p147)(includes o155 p155)(includes o155 p162)(includes o155 p169)(includes o155 p172)

(waiting o156)
(includes o156 p128)(includes o156 p174)

(waiting o157)
(includes o157 p3)(includes o157 p106)(includes o157 p113)(includes o157 p149)(includes o157 p162)(includes o157 p174)(includes o157 p176)(includes o157 p179)

(waiting o158)
(includes o158 p98)(includes o158 p100)(includes o158 p124)(includes o158 p163)(includes o158 p164)(includes o158 p172)

(waiting o159)
(includes o159 p29)(includes o159 p107)(includes o159 p143)(includes o159 p160)(includes o159 p184)

(waiting o160)
(includes o160 p77)(includes o160 p159)(includes o160 p162)(includes o160 p176)

(waiting o161)
(includes o161 p71)(includes o161 p81)(includes o161 p127)(includes o161 p178)

(waiting o162)
(includes o162 p77)(includes o162 p166)(includes o162 p169)(includes o162 p173)(includes o162 p174)(includes o162 p175)

(waiting o163)
(includes o163 p72)(includes o163 p114)(includes o163 p119)(includes o163 p127)(includes o163 p134)(includes o163 p139)(includes o163 p144)(includes o163 p154)(includes o163 p155)(includes o163 p159)(includes o163 p170)(includes o163 p181)(includes o163 p183)

(waiting o164)
(includes o164 p83)(includes o164 p94)(includes o164 p145)(includes o164 p147)(includes o164 p158)

(waiting o165)
(includes o165 p72)(includes o165 p92)(includes o165 p131)(includes o165 p157)(includes o165 p165)(includes o165 p167)

(waiting o166)
(includes o166 p135)(includes o166 p139)(includes o166 p166)

(waiting o167)
(includes o167 p151)(includes o167 p173)

(waiting o168)
(includes o168 p6)(includes o168 p84)(includes o168 p163)(includes o168 p166)(includes o168 p183)

(waiting o169)
(includes o169 p132)(includes o169 p140)(includes o169 p156)(includes o169 p163)(includes o169 p183)

(waiting o170)
(includes o170 p20)(includes o170 p182)

(waiting o171)
(includes o171 p21)(includes o171 p73)(includes o171 p121)(includes o171 p163)(includes o171 p170)(includes o171 p173)(includes o171 p185)

(waiting o172)
(includes o172 p97)(includes o172 p133)(includes o172 p152)(includes o172 p167)

(waiting o173)
(includes o173 p129)(includes o173 p143)(includes o173 p160)(includes o173 p176)(includes o173 p183)

(waiting o174)
(includes o174 p46)(includes o174 p97)(includes o174 p139)(includes o174 p145)

(waiting o175)
(includes o175 p28)(includes o175 p83)(includes o175 p106)(includes o175 p114)(includes o175 p156)(includes o175 p163)(includes o175 p166)(includes o175 p177)(includes o175 p180)

(waiting o176)
(includes o176 p124)(includes o176 p159)(includes o176 p163)

(waiting o177)
(includes o177 p8)(includes o177 p147)(includes o177 p150)(includes o177 p181)

(waiting o178)
(includes o178 p9)(includes o178 p29)(includes o178 p83)(includes o178 p93)(includes o178 p161)(includes o178 p174)(includes o178 p185)

(waiting o179)
(includes o179 p42)(includes o179 p73)(includes o179 p177)(includes o179 p183)

(waiting o180)
(includes o180 p131)(includes o180 p156)(includes o180 p160)(includes o180 p174)(includes o180 p181)(includes o180 p184)

(waiting o181)
(includes o181 p52)(includes o181 p87)(includes o181 p104)

(waiting o182)
(includes o182 p152)(includes o182 p178)(includes o182 p181)(includes o182 p183)

(waiting o183)
(includes o183 p88)(includes o183 p134)(includes o183 p141)(includes o183 p148)

(waiting o184)
(includes o184 p35)(includes o184 p164)(includes o184 p182)

(waiting o185)
(includes o185 p15)(includes o185 p79)(includes o185 p154)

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
))
(:metric minimize (total-cost))

)

