; Transport city-sequential-111nodes-1000size-3degree-100mindistance-7trucks-111packages-3seed

(define (problem transport-city-sequential-111nodes-1000size-3degree-100mindistance-7trucks-111packages-3seed)
 (:domain transport)
 (:objects
  city-loc-1 - location
  city-loc-2 - location
  city-loc-3 - location
  city-loc-4 - location
  city-loc-5 - location
  city-loc-6 - location
  city-loc-7 - location
  city-loc-8 - location
  city-loc-9 - location
  city-loc-10 - location
  city-loc-11 - location
  city-loc-12 - location
  city-loc-13 - location
  city-loc-14 - location
  city-loc-15 - location
  city-loc-16 - location
  city-loc-17 - location
  city-loc-18 - location
  city-loc-19 - location
  city-loc-20 - location
  city-loc-21 - location
  city-loc-22 - location
  city-loc-23 - location
  city-loc-24 - location
  city-loc-25 - location
  city-loc-26 - location
  city-loc-27 - location
  city-loc-28 - location
  city-loc-29 - location
  city-loc-30 - location
  city-loc-31 - location
  city-loc-32 - location
  city-loc-33 - location
  city-loc-34 - location
  city-loc-35 - location
  city-loc-36 - location
  city-loc-37 - location
  city-loc-38 - location
  city-loc-39 - location
  city-loc-40 - location
  city-loc-41 - location
  city-loc-42 - location
  city-loc-43 - location
  city-loc-44 - location
  city-loc-45 - location
  city-loc-46 - location
  city-loc-47 - location
  city-loc-48 - location
  city-loc-49 - location
  city-loc-50 - location
  city-loc-51 - location
  city-loc-52 - location
  city-loc-53 - location
  city-loc-54 - location
  city-loc-55 - location
  city-loc-56 - location
  city-loc-57 - location
  city-loc-58 - location
  city-loc-59 - location
  city-loc-60 - location
  city-loc-61 - location
  city-loc-62 - location
  city-loc-63 - location
  city-loc-64 - location
  city-loc-65 - location
  city-loc-66 - location
  city-loc-67 - location
  city-loc-68 - location
  city-loc-69 - location
  city-loc-70 - location
  city-loc-71 - location
  city-loc-72 - location
  city-loc-73 - location
  city-loc-74 - location
  city-loc-75 - location
  city-loc-76 - location
  city-loc-77 - location
  city-loc-78 - location
  city-loc-79 - location
  city-loc-80 - location
  city-loc-81 - location
  city-loc-82 - location
  city-loc-83 - location
  city-loc-84 - location
  city-loc-85 - location
  city-loc-86 - location
  city-loc-87 - location
  city-loc-88 - location
  city-loc-89 - location
  city-loc-90 - location
  city-loc-91 - location
  city-loc-92 - location
  city-loc-93 - location
  city-loc-94 - location
  city-loc-95 - location
  city-loc-96 - location
  city-loc-97 - location
  city-loc-98 - location
  city-loc-99 - location
  city-loc-100 - location
  city-loc-101 - location
  city-loc-102 - location
  city-loc-103 - location
  city-loc-104 - location
  city-loc-105 - location
  city-loc-106 - location
  city-loc-107 - location
  city-loc-108 - location
  city-loc-109 - location
  city-loc-110 - location
  city-loc-111 - location
  truck-1 - vehicle
  truck-2 - vehicle
  truck-3 - vehicle
  truck-4 - vehicle
  truck-5 - vehicle
  truck-6 - vehicle
  truck-7 - vehicle
  package-1 - package
  package-2 - package
  package-3 - package
  package-4 - package
  package-5 - package
  package-6 - package
  package-7 - package
  package-8 - package
  package-9 - package
  package-10 - package
  package-11 - package
  package-12 - package
  package-13 - package
  package-14 - package
  package-15 - package
  package-16 - package
  package-17 - package
  package-18 - package
  package-19 - package
  package-20 - package
  package-21 - package
  package-22 - package
  package-23 - package
  package-24 - package
  package-25 - package
  package-26 - package
  package-27 - package
  package-28 - package
  package-29 - package
  package-30 - package
  package-31 - package
  package-32 - package
  package-33 - package
  package-34 - package
  package-35 - package
  package-36 - package
  package-37 - package
  package-38 - package
  package-39 - package
  package-40 - package
  package-41 - package
  package-42 - package
  package-43 - package
  package-44 - package
  package-45 - package
  package-46 - package
  package-47 - package
  package-48 - package
  package-49 - package
  package-50 - package
  package-51 - package
  package-52 - package
  package-53 - package
  package-54 - package
  package-55 - package
  package-56 - package
  package-57 - package
  package-58 - package
  package-59 - package
  package-60 - package
  package-61 - package
  package-62 - package
  package-63 - package
  package-64 - package
  package-65 - package
  package-66 - package
  package-67 - package
  package-68 - package
  package-69 - package
  package-70 - package
  package-71 - package
  package-72 - package
  package-73 - package
  package-74 - package
  package-75 - package
  package-76 - package
  package-77 - package
  package-78 - package
  package-79 - package
  package-80 - package
  package-81 - package
  package-82 - package
  package-83 - package
  package-84 - package
  package-85 - package
  package-86 - package
  package-87 - package
  package-88 - package
  package-89 - package
  package-90 - package
  package-91 - package
  package-92 - package
  package-93 - package
  package-94 - package
  package-95 - package
  package-96 - package
  package-97 - package
  package-98 - package
  package-99 - package
  package-100 - package
  package-101 - package
  package-102 - package
  package-103 - package
  package-104 - package
  package-105 - package
  package-106 - package
  package-107 - package
  package-108 - package
  package-109 - package
  package-110 - package
  package-111 - package
  capacity-0 - capacity-number
  capacity-1 - capacity-number
  capacity-2 - capacity-number
  capacity-3 - capacity-number
  capacity-4 - capacity-number
 )
 (:init
  (= (total-cost) 0)
  (capacity-predecessor capacity-0 capacity-1)
  (capacity-predecessor capacity-1 capacity-2)
  (capacity-predecessor capacity-2 capacity-3)
  (capacity-predecessor capacity-3 capacity-4)
  ; 930,715 -> 787,667
  (road city-loc-10 city-loc-4)
  (= (road-length city-loc-10 city-loc-4) 16)
  ; 787,667 -> 930,715
  (road city-loc-4 city-loc-10)
  (= (road-length city-loc-4 city-loc-10) 16)
  ; 1419,783 -> 1311,893
  (road city-loc-11 city-loc-2)
  (= (road-length city-loc-11 city-loc-2) 16)
  ; 1311,893 -> 1419,783
  (road city-loc-2 city-loc-11)
  (= (road-length city-loc-2 city-loc-11) 16)
  ; 128,825 -> 268,716
  (road city-loc-13 city-loc-1)
  (= (road-length city-loc-13 city-loc-1) 18)
  ; 268,716 -> 128,825
  (road city-loc-1 city-loc-13)
  (= (road-length city-loc-1 city-loc-13) 18)
  ; 347,858 -> 268,716
  (road city-loc-16 city-loc-1)
  (= (road-length city-loc-16 city-loc-1) 17)
  ; 268,716 -> 347,858
  (road city-loc-1 city-loc-16)
  (= (road-length city-loc-1 city-loc-16) 17)
  ; 266,1298 -> 185,1385
  (road city-loc-18 city-loc-5)
  (= (road-length city-loc-18 city-loc-5) 12)
  ; 185,1385 -> 266,1298
  (road city-loc-5 city-loc-18)
  (= (road-length city-loc-5 city-loc-18) 12)
  ; 149,192 -> 48,151
  (road city-loc-19 city-loc-9)
  (= (road-length city-loc-19 city-loc-9) 11)
  ; 48,151 -> 149,192
  (road city-loc-9 city-loc-19)
  (= (road-length city-loc-9 city-loc-19) 11)
  ; 149,192 -> 218,61
  (road city-loc-19 city-loc-12)
  (= (road-length city-loc-19 city-loc-12) 15)
  ; 218,61 -> 149,192
  (road city-loc-12 city-loc-19)
  (= (road-length city-loc-12 city-loc-19) 15)
  ; 702,385 -> 724,287
  (road city-loc-24 city-loc-20)
  (= (road-length city-loc-24 city-loc-20) 10)
  ; 724,287 -> 702,385
  (road city-loc-20 city-loc-24)
  (= (road-length city-loc-20 city-loc-24) 10)
  ; 1386,689 -> 1419,783
  (road city-loc-26 city-loc-11)
  (= (road-length city-loc-26 city-loc-11) 10)
  ; 1419,783 -> 1386,689
  (road city-loc-11 city-loc-26)
  (= (road-length city-loc-11 city-loc-26) 10)
  ; 103,994 -> 199,1034
  (road city-loc-29 city-loc-3)
  (= (road-length city-loc-29 city-loc-3) 11)
  ; 199,1034 -> 103,994
  (road city-loc-3 city-loc-29)
  (= (road-length city-loc-3 city-loc-29) 11)
  ; 103,994 -> 128,825
  (road city-loc-29 city-loc-13)
  (= (road-length city-loc-29 city-loc-13) 18)
  ; 128,825 -> 103,994
  (road city-loc-13 city-loc-29)
  (= (road-length city-loc-13 city-loc-29) 18)
  ; 384,1268 -> 266,1298
  (road city-loc-30 city-loc-18)
  (= (road-length city-loc-30 city-loc-18) 13)
  ; 266,1298 -> 384,1268
  (road city-loc-18 city-loc-30)
  (= (road-length city-loc-18 city-loc-30) 13)
  ; 384,1268 -> 438,1108
  (road city-loc-30 city-loc-27)
  (= (road-length city-loc-30 city-loc-27) 17)
  ; 438,1108 -> 384,1268
  (road city-loc-27 city-loc-30)
  (= (road-length city-loc-27 city-loc-30) 17)
  ; 312,293 -> 214,403
  (road city-loc-34 city-loc-28)
  (= (road-length city-loc-34 city-loc-28) 15)
  ; 214,403 -> 312,293
  (road city-loc-28 city-loc-34)
  (= (road-length city-loc-28 city-loc-34) 15)
  ; 1444,555 -> 1386,689
  (road city-loc-35 city-loc-26)
  (= (road-length city-loc-35 city-loc-26) 15)
  ; 1386,689 -> 1444,555
  (road city-loc-26 city-loc-35)
  (= (road-length city-loc-26 city-loc-35) 15)
  ; 1112,959 -> 1202,1081
  (road city-loc-36 city-loc-6)
  (= (road-length city-loc-36 city-loc-6) 16)
  ; 1202,1081 -> 1112,959
  (road city-loc-6 city-loc-36)
  (= (road-length city-loc-6 city-loc-36) 16)
  ; 1112,959 -> 1039,863
  (road city-loc-36 city-loc-23)
  (= (road-length city-loc-36 city-loc-23) 13)
  ; 1039,863 -> 1112,959
  (road city-loc-23 city-loc-36)
  (= (road-length city-loc-23 city-loc-36) 13)
  ; 1161,280 -> 1266,377
  (road city-loc-38 city-loc-22)
  (= (road-length city-loc-38 city-loc-22) 15)
  ; 1266,377 -> 1161,280
  (road city-loc-22 city-loc-38)
  (= (road-length city-loc-22 city-loc-38) 15)
  ; 680,662 -> 787,667
  (road city-loc-39 city-loc-4)
  (= (road-length city-loc-39 city-loc-4) 11)
  ; 787,667 -> 680,662
  (road city-loc-4 city-loc-39)
  (= (road-length city-loc-4 city-loc-39) 11)
  ; 680,662 -> 558,631
  (road city-loc-39 city-loc-32)
  (= (road-length city-loc-39 city-loc-32) 13)
  ; 558,631 -> 680,662
  (road city-loc-32 city-loc-39)
  (= (road-length city-loc-32 city-loc-39) 13)
  ; 435,683 -> 268,716
  (road city-loc-41 city-loc-1)
  (= (road-length city-loc-41 city-loc-1) 17)
  ; 268,716 -> 435,683
  (road city-loc-1 city-loc-41)
  (= (road-length city-loc-1 city-loc-41) 17)
  ; 435,683 -> 368,520
  (road city-loc-41 city-loc-21)
  (= (road-length city-loc-41 city-loc-21) 18)
  ; 368,520 -> 435,683
  (road city-loc-21 city-loc-41)
  (= (road-length city-loc-21 city-loc-41) 18)
  ; 435,683 -> 529,826
  (road city-loc-41 city-loc-31)
  (= (road-length city-loc-41 city-loc-31) 18)
  ; 529,826 -> 435,683
  (road city-loc-31 city-loc-41)
  (= (road-length city-loc-31 city-loc-41) 18)
  ; 435,683 -> 558,631
  (road city-loc-41 city-loc-32)
  (= (road-length city-loc-41 city-loc-32) 14)
  ; 558,631 -> 435,683
  (road city-loc-32 city-loc-41)
  (= (road-length city-loc-32 city-loc-41) 14)
  ; 797,884 -> 681,940
  (road city-loc-42 city-loc-37)
  (= (road-length city-loc-42 city-loc-37) 13)
  ; 681,940 -> 797,884
  (road city-loc-37 city-loc-42)
  (= (road-length city-loc-37 city-loc-42) 13)
  ; 845,472 -> 702,385
  (road city-loc-43 city-loc-24)
  (= (road-length city-loc-43 city-loc-24) 17)
  ; 702,385 -> 845,472
  (road city-loc-24 city-loc-43)
  (= (road-length city-loc-24 city-loc-43) 17)
  ; 1229,1409 -> 1352,1375
  (road city-loc-44 city-loc-7)
  (= (road-length city-loc-44 city-loc-7) 13)
  ; 1352,1375 -> 1229,1409
  (road city-loc-7 city-loc-44)
  (= (road-length city-loc-7 city-loc-44) 13)
  ; 1185,468 -> 1266,377
  (road city-loc-45 city-loc-22)
  (= (road-length city-loc-45 city-loc-22) 13)
  ; 1266,377 -> 1185,468
  (road city-loc-22 city-loc-45)
  (= (road-length city-loc-22 city-loc-45) 13)
  ; 1336,1272 -> 1352,1375
  (road city-loc-46 city-loc-7)
  (= (road-length city-loc-46 city-loc-7) 11)
  ; 1352,1375 -> 1336,1272
  (road city-loc-7 city-loc-46)
  (= (road-length city-loc-7 city-loc-46) 11)
  ; 1336,1272 -> 1229,1409
  (road city-loc-46 city-loc-44)
  (= (road-length city-loc-46 city-loc-44) 18)
  ; 1229,1409 -> 1336,1272
  (road city-loc-44 city-loc-46)
  (= (road-length city-loc-44 city-loc-46) 18)
  ; 1133,787 -> 1039,863
  (road city-loc-47 city-loc-23)
  (= (road-length city-loc-47 city-loc-23) 13)
  ; 1039,863 -> 1133,787
  (road city-loc-23 city-loc-47)
  (= (road-length city-loc-23 city-loc-47) 13)
  ; 1133,787 -> 1112,959
  (road city-loc-47 city-loc-36)
  (= (road-length city-loc-47 city-loc-36) 18)
  ; 1112,959 -> 1133,787
  (road city-loc-36 city-loc-47)
  (= (road-length city-loc-36 city-loc-47) 18)
  ; 1199,670 -> 1133,787
  (road city-loc-50 city-loc-47)
  (= (road-length city-loc-50 city-loc-47) 14)
  ; 1133,787 -> 1199,670
  (road city-loc-47 city-loc-50)
  (= (road-length city-loc-47 city-loc-50) 14)
  ; 365,392 -> 368,520
  (road city-loc-51 city-loc-21)
  (= (road-length city-loc-51 city-loc-21) 13)
  ; 368,520 -> 365,392
  (road city-loc-21 city-loc-51)
  (= (road-length city-loc-21 city-loc-51) 13)
  ; 365,392 -> 214,403
  (road city-loc-51 city-loc-28)
  (= (road-length city-loc-51 city-loc-28) 16)
  ; 214,403 -> 365,392
  (road city-loc-28 city-loc-51)
  (= (road-length city-loc-28 city-loc-51) 16)
  ; 365,392 -> 312,293
  (road city-loc-51 city-loc-34)
  (= (road-length city-loc-51 city-loc-34) 12)
  ; 312,293 -> 365,392
  (road city-loc-34 city-loc-51)
  (= (road-length city-loc-34 city-loc-51) 12)
  ; 955,918 -> 1039,863
  (road city-loc-52 city-loc-23)
  (= (road-length city-loc-52 city-loc-23) 10)
  ; 1039,863 -> 955,918
  (road city-loc-23 city-loc-52)
  (= (road-length city-loc-23 city-loc-52) 10)
  ; 955,918 -> 1112,959
  (road city-loc-52 city-loc-36)
  (= (road-length city-loc-52 city-loc-36) 17)
  ; 1112,959 -> 955,918
  (road city-loc-36 city-loc-52)
  (= (road-length city-loc-36 city-loc-52) 17)
  ; 955,918 -> 797,884
  (road city-loc-52 city-loc-42)
  (= (road-length city-loc-52 city-loc-42) 17)
  ; 797,884 -> 955,918
  (road city-loc-42 city-loc-52)
  (= (road-length city-loc-42 city-loc-52) 17)
  ; 1118,1140 -> 1202,1081
  (road city-loc-53 city-loc-6)
  (= (road-length city-loc-53 city-loc-6) 11)
  ; 1202,1081 -> 1118,1140
  (road city-loc-6 city-loc-53)
  (= (road-length city-loc-6 city-loc-53) 11)
  ; 1118,1140 -> 1004,1229
  (road city-loc-53 city-loc-33)
  (= (road-length city-loc-53 city-loc-33) 15)
  ; 1004,1229 -> 1118,1140
  (road city-loc-33 city-loc-53)
  (= (road-length city-loc-33 city-loc-53) 15)
  ; 1047,566 -> 1185,468
  (road city-loc-54 city-loc-45)
  (= (road-length city-loc-54 city-loc-45) 17)
  ; 1185,468 -> 1047,566
  (road city-loc-45 city-loc-54)
  (= (road-length city-loc-45 city-loc-54) 17)
  ; 878,169 -> 756,105
  (road city-loc-56 city-loc-15)
  (= (road-length city-loc-56 city-loc-15) 14)
  ; 756,105 -> 878,169
  (road city-loc-15 city-loc-56)
  (= (road-length city-loc-15 city-loc-56) 14)
  ; 878,169 -> 991,215
  (road city-loc-56 city-loc-49)
  (= (road-length city-loc-56 city-loc-49) 13)
  ; 991,215 -> 878,169
  (road city-loc-49 city-loc-56)
  (= (road-length city-loc-49 city-loc-56) 13)
  ; 445,1444 -> 573,1320
  (road city-loc-57 city-loc-55)
  (= (road-length city-loc-57 city-loc-55) 18)
  ; 573,1320 -> 445,1444
  (road city-loc-55 city-loc-57)
  (= (road-length city-loc-55 city-loc-57) 18)
  ; 911,1154 -> 772,1246
  (road city-loc-58 city-loc-17)
  (= (road-length city-loc-58 city-loc-17) 17)
  ; 772,1246 -> 911,1154
  (road city-loc-17 city-loc-58)
  (= (road-length city-loc-17 city-loc-58) 17)
  ; 911,1154 -> 1004,1229
  (road city-loc-58 city-loc-33)
  (= (road-length city-loc-58 city-loc-33) 12)
  ; 1004,1229 -> 911,1154
  (road city-loc-33 city-loc-58)
  (= (road-length city-loc-33 city-loc-58) 12)
  ; 1455,890 -> 1311,893
  (road city-loc-59 city-loc-2)
  (= (road-length city-loc-59 city-loc-2) 15)
  ; 1311,893 -> 1455,890
  (road city-loc-2 city-loc-59)
  (= (road-length city-loc-2 city-loc-59) 15)
  ; 1455,890 -> 1419,783
  (road city-loc-59 city-loc-11)
  (= (road-length city-loc-59 city-loc-11) 12)
  ; 1419,783 -> 1455,890
  (road city-loc-11 city-loc-59)
  (= (road-length city-loc-11 city-loc-59) 12)
  ; 1436,1246 -> 1352,1375
  (road city-loc-60 city-loc-7)
  (= (road-length city-loc-60 city-loc-7) 16)
  ; 1352,1375 -> 1436,1246
  (road city-loc-7 city-loc-60)
  (= (road-length city-loc-7 city-loc-60) 16)
  ; 1436,1246 -> 1336,1272
  (road city-loc-60 city-loc-46)
  (= (road-length city-loc-60 city-loc-46) 11)
  ; 1336,1272 -> 1436,1246
  (road city-loc-46 city-loc-60)
  (= (road-length city-loc-46 city-loc-60) 11)
  ; 319,103 -> 218,61
  (road city-loc-61 city-loc-12)
  (= (road-length city-loc-61 city-loc-12) 11)
  ; 218,61 -> 319,103
  (road city-loc-12 city-loc-61)
  (= (road-length city-loc-12 city-loc-61) 11)
  ; 1062,331 -> 1161,280
  (road city-loc-62 city-loc-38)
  (= (road-length city-loc-62 city-loc-38) 12)
  ; 1161,280 -> 1062,331
  (road city-loc-38 city-loc-62)
  (= (road-length city-loc-38 city-loc-62) 12)
  ; 1062,331 -> 991,215
  (road city-loc-62 city-loc-49)
  (= (road-length city-loc-62 city-loc-49) 14)
  ; 991,215 -> 1062,331
  (road city-loc-49 city-loc-62)
  (= (road-length city-loc-49 city-loc-62) 14)
  ; 1090,1334 -> 1004,1229
  (road city-loc-63 city-loc-33)
  (= (road-length city-loc-63 city-loc-33) 14)
  ; 1004,1229 -> 1090,1334
  (road city-loc-33 city-loc-63)
  (= (road-length city-loc-33 city-loc-63) 14)
  ; 1090,1334 -> 1229,1409
  (road city-loc-63 city-loc-44)
  (= (road-length city-loc-63 city-loc-44) 16)
  ; 1229,1409 -> 1090,1334
  (road city-loc-44 city-loc-63)
  (= (road-length city-loc-44 city-loc-63) 16)
  ; 1024,453 -> 845,472
  (road city-loc-64 city-loc-43)
  (= (road-length city-loc-64 city-loc-43) 18)
  ; 845,472 -> 1024,453
  (road city-loc-43 city-loc-64)
  (= (road-length city-loc-43 city-loc-64) 18)
  ; 1024,453 -> 1185,468
  (road city-loc-64 city-loc-45)
  (= (road-length city-loc-64 city-loc-45) 17)
  ; 1185,468 -> 1024,453
  (road city-loc-45 city-loc-64)
  (= (road-length city-loc-45 city-loc-64) 17)
  ; 1024,453 -> 1047,566
  (road city-loc-64 city-loc-54)
  (= (road-length city-loc-64 city-loc-54) 12)
  ; 1047,566 -> 1024,453
  (road city-loc-54 city-loc-64)
  (= (road-length city-loc-54 city-loc-64) 12)
  ; 1024,453 -> 1062,331
  (road city-loc-64 city-loc-62)
  (= (road-length city-loc-64 city-loc-62) 13)
  ; 1062,331 -> 1024,453
  (road city-loc-62 city-loc-64)
  (= (road-length city-loc-62 city-loc-64) 13)
  ; 552,1154 -> 438,1108
  (road city-loc-65 city-loc-27)
  (= (road-length city-loc-65 city-loc-27) 13)
  ; 438,1108 -> 552,1154
  (road city-loc-27 city-loc-65)
  (= (road-length city-loc-27 city-loc-65) 13)
  ; 552,1154 -> 573,1320
  (road city-loc-65 city-loc-55)
  (= (road-length city-loc-65 city-loc-55) 17)
  ; 573,1320 -> 552,1154
  (road city-loc-55 city-loc-65)
  (= (road-length city-loc-55 city-loc-65) 17)
  ; 861,794 -> 787,667
  (road city-loc-66 city-loc-4)
  (= (road-length city-loc-66 city-loc-4) 15)
  ; 787,667 -> 861,794
  (road city-loc-4 city-loc-66)
  (= (road-length city-loc-4 city-loc-66) 15)
  ; 861,794 -> 930,715
  (road city-loc-66 city-loc-10)
  (= (road-length city-loc-66 city-loc-10) 11)
  ; 930,715 -> 861,794
  (road city-loc-10 city-loc-66)
  (= (road-length city-loc-10 city-loc-66) 11)
  ; 861,794 -> 797,884
  (road city-loc-66 city-loc-42)
  (= (road-length city-loc-66 city-loc-42) 11)
  ; 797,884 -> 861,794
  (road city-loc-42 city-loc-66)
  (= (road-length city-loc-42 city-loc-66) 11)
  ; 861,794 -> 955,918
  (road city-loc-66 city-loc-52)
  (= (road-length city-loc-66 city-loc-52) 16)
  ; 955,918 -> 861,794
  (road city-loc-52 city-loc-66)
  (= (road-length city-loc-52 city-loc-66) 16)
  ; 1277,146 -> 1161,280
  (road city-loc-67 city-loc-38)
  (= (road-length city-loc-67 city-loc-38) 18)
  ; 1161,280 -> 1277,146
  (road city-loc-38 city-loc-67)
  (= (road-length city-loc-38 city-loc-67) 18)
  ; 262,924 -> 199,1034
  (road city-loc-68 city-loc-3)
  (= (road-length city-loc-68 city-loc-3) 13)
  ; 199,1034 -> 262,924
  (road city-loc-3 city-loc-68)
  (= (road-length city-loc-3 city-loc-68) 13)
  ; 262,924 -> 128,825
  (road city-loc-68 city-loc-13)
  (= (road-length city-loc-68 city-loc-13) 17)
  ; 128,825 -> 262,924
  (road city-loc-13 city-loc-68)
  (= (road-length city-loc-13 city-loc-68) 17)
  ; 262,924 -> 347,858
  (road city-loc-68 city-loc-16)
  (= (road-length city-loc-68 city-loc-16) 11)
  ; 347,858 -> 262,924
  (road city-loc-16 city-loc-68)
  (= (road-length city-loc-16 city-loc-68) 11)
  ; 262,924 -> 103,994
  (road city-loc-68 city-loc-29)
  (= (road-length city-loc-68 city-loc-29) 18)
  ; 103,994 -> 262,924
  (road city-loc-29 city-loc-68)
  (= (road-length city-loc-29 city-loc-68) 18)
  ; 1425,988 -> 1311,893
  (road city-loc-69 city-loc-2)
  (= (road-length city-loc-69 city-loc-2) 15)
  ; 1311,893 -> 1425,988
  (road city-loc-2 city-loc-69)
  (= (road-length city-loc-2 city-loc-69) 15)
  ; 1425,988 -> 1455,890
  (road city-loc-69 city-loc-59)
  (= (road-length city-loc-69 city-loc-59) 11)
  ; 1455,890 -> 1425,988
  (road city-loc-59 city-loc-69)
  (= (road-length city-loc-59 city-loc-69) 11)
  ; 97,1314 -> 185,1385
  (road city-loc-70 city-loc-5)
  (= (road-length city-loc-70 city-loc-5) 12)
  ; 185,1385 -> 97,1314
  (road city-loc-5 city-loc-70)
  (= (road-length city-loc-5 city-loc-70) 12)
  ; 97,1314 -> 266,1298
  (road city-loc-70 city-loc-18)
  (= (road-length city-loc-70 city-loc-18) 17)
  ; 266,1298 -> 97,1314
  (road city-loc-18 city-loc-70)
  (= (road-length city-loc-18 city-loc-70) 17)
  ; 1061,1050 -> 1202,1081
  (road city-loc-71 city-loc-6)
  (= (road-length city-loc-71 city-loc-6) 15)
  ; 1202,1081 -> 1061,1050
  (road city-loc-6 city-loc-71)
  (= (road-length city-loc-6 city-loc-71) 15)
  ; 1061,1050 -> 1112,959
  (road city-loc-71 city-loc-36)
  (= (road-length city-loc-71 city-loc-36) 11)
  ; 1112,959 -> 1061,1050
  (road city-loc-36 city-loc-71)
  (= (road-length city-loc-36 city-loc-71) 11)
  ; 1061,1050 -> 955,918
  (road city-loc-71 city-loc-52)
  (= (road-length city-loc-71 city-loc-52) 17)
  ; 955,918 -> 1061,1050
  (road city-loc-52 city-loc-71)
  (= (road-length city-loc-52 city-loc-71) 17)
  ; 1061,1050 -> 1118,1140
  (road city-loc-71 city-loc-53)
  (= (road-length city-loc-71 city-loc-53) 11)
  ; 1118,1140 -> 1061,1050
  (road city-loc-53 city-loc-71)
  (= (road-length city-loc-53 city-loc-71) 11)
  ; 888,322 -> 724,287
  (road city-loc-72 city-loc-20)
  (= (road-length city-loc-72 city-loc-20) 17)
  ; 724,287 -> 888,322
  (road city-loc-20 city-loc-72)
  (= (road-length city-loc-20 city-loc-72) 17)
  ; 888,322 -> 845,472
  (road city-loc-72 city-loc-43)
  (= (road-length city-loc-72 city-loc-43) 16)
  ; 845,472 -> 888,322
  (road city-loc-43 city-loc-72)
  (= (road-length city-loc-43 city-loc-72) 16)
  ; 888,322 -> 991,215
  (road city-loc-72 city-loc-49)
  (= (road-length city-loc-72 city-loc-49) 15)
  ; 991,215 -> 888,322
  (road city-loc-49 city-loc-72)
  (= (road-length city-loc-49 city-loc-72) 15)
  ; 888,322 -> 878,169
  (road city-loc-72 city-loc-56)
  (= (road-length city-loc-72 city-loc-56) 16)
  ; 878,169 -> 888,322
  (road city-loc-56 city-loc-72)
  (= (road-length city-loc-56 city-loc-72) 16)
  ; 888,322 -> 1062,331
  (road city-loc-72 city-loc-62)
  (= (road-length city-loc-72 city-loc-62) 18)
  ; 1062,331 -> 888,322
  (road city-loc-62 city-loc-72)
  (= (road-length city-loc-62 city-loc-72) 18)
  ; 1338,514 -> 1266,377
  (road city-loc-73 city-loc-22)
  (= (road-length city-loc-73 city-loc-22) 16)
  ; 1266,377 -> 1338,514
  (road city-loc-22 city-loc-73)
  (= (road-length city-loc-22 city-loc-73) 16)
  ; 1338,514 -> 1444,555
  (road city-loc-73 city-loc-35)
  (= (road-length city-loc-73 city-loc-35) 12)
  ; 1444,555 -> 1338,514
  (road city-loc-35 city-loc-73)
  (= (road-length city-loc-35 city-loc-73) 12)
  ; 1338,514 -> 1185,468
  (road city-loc-73 city-loc-45)
  (= (road-length city-loc-73 city-loc-45) 16)
  ; 1185,468 -> 1338,514
  (road city-loc-45 city-loc-73)
  (= (road-length city-loc-45 city-loc-73) 16)
  ; 787,1366 -> 772,1246
  (road city-loc-74 city-loc-17)
  (= (road-length city-loc-74 city-loc-17) 13)
  ; 772,1246 -> 787,1366
  (road city-loc-17 city-loc-74)
  (= (road-length city-loc-17 city-loc-74) 13)
  ; 1151,128 -> 1161,280
  (road city-loc-75 city-loc-38)
  (= (road-length city-loc-75 city-loc-38) 16)
  ; 1161,280 -> 1151,128
  (road city-loc-38 city-loc-75)
  (= (road-length city-loc-38 city-loc-75) 16)
  ; 1151,128 -> 1277,146
  (road city-loc-75 city-loc-67)
  (= (road-length city-loc-75 city-loc-67) 13)
  ; 1277,146 -> 1151,128
  (road city-loc-67 city-loc-75)
  (= (road-length city-loc-67 city-loc-75) 13)
  ; 1049,73 -> 991,215
  (road city-loc-76 city-loc-49)
  (= (road-length city-loc-76 city-loc-49) 16)
  ; 991,215 -> 1049,73
  (road city-loc-49 city-loc-76)
  (= (road-length city-loc-49 city-loc-76) 16)
  ; 1049,73 -> 1151,128
  (road city-loc-76 city-loc-75)
  (= (road-length city-loc-76 city-loc-75) 12)
  ; 1151,128 -> 1049,73
  (road city-loc-75 city-loc-76)
  (= (road-length city-loc-75 city-loc-76) 12)
  ; 1491,710 -> 1419,783
  (road city-loc-77 city-loc-11)
  (= (road-length city-loc-77 city-loc-11) 11)
  ; 1419,783 -> 1491,710
  (road city-loc-11 city-loc-77)
  (= (road-length city-loc-11 city-loc-77) 11)
  ; 1491,710 -> 1386,689
  (road city-loc-77 city-loc-26)
  (= (road-length city-loc-77 city-loc-26) 11)
  ; 1386,689 -> 1491,710
  (road city-loc-26 city-loc-77)
  (= (road-length city-loc-26 city-loc-77) 11)
  ; 1491,710 -> 1444,555
  (road city-loc-77 city-loc-35)
  (= (road-length city-loc-77 city-loc-35) 17)
  ; 1444,555 -> 1491,710
  (road city-loc-35 city-loc-77)
  (= (road-length city-loc-35 city-loc-77) 17)
  ; 774,994 -> 681,940
  (road city-loc-78 city-loc-37)
  (= (road-length city-loc-78 city-loc-37) 11)
  ; 681,940 -> 774,994
  (road city-loc-37 city-loc-78)
  (= (road-length city-loc-37 city-loc-78) 11)
  ; 774,994 -> 797,884
  (road city-loc-78 city-loc-42)
  (= (road-length city-loc-78 city-loc-42) 12)
  ; 797,884 -> 774,994
  (road city-loc-42 city-loc-78)
  (= (road-length city-loc-42 city-loc-78) 12)
  ; 634,90 -> 756,105
  (road city-loc-79 city-loc-15)
  (= (road-length city-loc-79 city-loc-15) 13)
  ; 756,105 -> 634,90
  (road city-loc-15 city-loc-79)
  (= (road-length city-loc-15 city-loc-79) 13)
  ; 634,90 -> 522,27
  (road city-loc-79 city-loc-48)
  (= (road-length city-loc-79 city-loc-48) 13)
  ; 522,27 -> 634,90
  (road city-loc-48 city-loc-79)
  (= (road-length city-loc-48 city-loc-79) 13)
  ; 31,864 -> 128,825
  (road city-loc-80 city-loc-13)
  (= (road-length city-loc-80 city-loc-13) 11)
  ; 128,825 -> 31,864
  (road city-loc-13 city-loc-80)
  (= (road-length city-loc-13 city-loc-80) 11)
  ; 31,864 -> 103,994
  (road city-loc-80 city-loc-29)
  (= (road-length city-loc-80 city-loc-29) 15)
  ; 103,994 -> 31,864
  (road city-loc-29 city-loc-80)
  (= (road-length city-loc-29 city-loc-80) 15)
  ; 228,503 -> 368,520
  (road city-loc-81 city-loc-21)
  (= (road-length city-loc-81 city-loc-21) 15)
  ; 368,520 -> 228,503
  (road city-loc-21 city-loc-81)
  (= (road-length city-loc-21 city-loc-81) 15)
  ; 228,503 -> 214,403
  (road city-loc-81 city-loc-28)
  (= (road-length city-loc-81 city-loc-28) 11)
  ; 214,403 -> 228,503
  (road city-loc-28 city-loc-81)
  (= (road-length city-loc-28 city-loc-81) 11)
  ; 228,503 -> 365,392
  (road city-loc-81 city-loc-51)
  (= (road-length city-loc-81 city-loc-51) 18)
  ; 365,392 -> 228,503
  (road city-loc-51 city-loc-81)
  (= (road-length city-loc-51 city-loc-81) 18)
  ; 1493,1432 -> 1352,1375
  (road city-loc-82 city-loc-7)
  (= (road-length city-loc-82 city-loc-7) 16)
  ; 1352,1375 -> 1493,1432
  (road city-loc-7 city-loc-82)
  (= (road-length city-loc-7 city-loc-82) 16)
  ; 301,606 -> 268,716
  (road city-loc-83 city-loc-1)
  (= (road-length city-loc-83 city-loc-1) 12)
  ; 268,716 -> 301,606
  (road city-loc-1 city-loc-83)
  (= (road-length city-loc-1 city-loc-83) 12)
  ; 301,606 -> 368,520
  (road city-loc-83 city-loc-21)
  (= (road-length city-loc-83 city-loc-21) 11)
  ; 368,520 -> 301,606
  (road city-loc-21 city-loc-83)
  (= (road-length city-loc-21 city-loc-83) 11)
  ; 301,606 -> 435,683
  (road city-loc-83 city-loc-41)
  (= (road-length city-loc-83 city-loc-41) 16)
  ; 435,683 -> 301,606
  (road city-loc-41 city-loc-83)
  (= (road-length city-loc-41 city-loc-83) 16)
  ; 301,606 -> 228,503
  (road city-loc-83 city-loc-81)
  (= (road-length city-loc-83 city-loc-81) 13)
  ; 228,503 -> 301,606
  (road city-loc-81 city-loc-83)
  (= (road-length city-loc-81 city-loc-83) 13)
  ; 1328,276 -> 1266,377
  (road city-loc-84 city-loc-22)
  (= (road-length city-loc-84 city-loc-22) 12)
  ; 1266,377 -> 1328,276
  (road city-loc-22 city-loc-84)
  (= (road-length city-loc-22 city-loc-84) 12)
  ; 1328,276 -> 1161,280
  (road city-loc-84 city-loc-38)
  (= (road-length city-loc-84 city-loc-38) 17)
  ; 1161,280 -> 1328,276
  (road city-loc-38 city-loc-84)
  (= (road-length city-loc-38 city-loc-84) 17)
  ; 1328,276 -> 1277,146
  (road city-loc-84 city-loc-67)
  (= (road-length city-loc-84 city-loc-67) 14)
  ; 1277,146 -> 1328,276
  (road city-loc-67 city-loc-84)
  (= (road-length city-loc-67 city-loc-84) 14)
  ; 684,526 -> 787,667
  (road city-loc-85 city-loc-4)
  (= (road-length city-loc-85 city-loc-4) 18)
  ; 787,667 -> 684,526
  (road city-loc-4 city-loc-85)
  (= (road-length city-loc-4 city-loc-85) 18)
  ; 684,526 -> 702,385
  (road city-loc-85 city-loc-24)
  (= (road-length city-loc-85 city-loc-24) 15)
  ; 702,385 -> 684,526
  (road city-loc-24 city-loc-85)
  (= (road-length city-loc-24 city-loc-85) 15)
  ; 684,526 -> 558,631
  (road city-loc-85 city-loc-32)
  (= (road-length city-loc-85 city-loc-32) 17)
  ; 558,631 -> 684,526
  (road city-loc-32 city-loc-85)
  (= (road-length city-loc-32 city-loc-85) 17)
  ; 684,526 -> 680,662
  (road city-loc-85 city-loc-39)
  (= (road-length city-loc-85 city-loc-39) 14)
  ; 680,662 -> 684,526
  (road city-loc-39 city-loc-85)
  (= (road-length city-loc-39 city-loc-85) 14)
  ; 684,526 -> 845,472
  (road city-loc-85 city-loc-43)
  (= (road-length city-loc-85 city-loc-43) 17)
  ; 845,472 -> 684,526
  (road city-loc-43 city-loc-85)
  (= (road-length city-loc-43 city-loc-85) 17)
  ; 589,1040 -> 438,1108
  (road city-loc-86 city-loc-27)
  (= (road-length city-loc-86 city-loc-27) 17)
  ; 438,1108 -> 589,1040
  (road city-loc-27 city-loc-86)
  (= (road-length city-loc-27 city-loc-86) 17)
  ; 589,1040 -> 681,940
  (road city-loc-86 city-loc-37)
  (= (road-length city-loc-86 city-loc-37) 14)
  ; 681,940 -> 589,1040
  (road city-loc-37 city-loc-86)
  (= (road-length city-loc-37 city-loc-86) 14)
  ; 589,1040 -> 552,1154
  (road city-loc-86 city-loc-65)
  (= (road-length city-loc-86 city-loc-65) 12)
  ; 552,1154 -> 589,1040
  (road city-loc-65 city-loc-86)
  (= (road-length city-loc-65 city-loc-86) 12)
  ; 469,415 -> 525,253
  (road city-loc-87 city-loc-8)
  (= (road-length city-loc-87 city-loc-8) 18)
  ; 525,253 -> 469,415
  (road city-loc-8 city-loc-87)
  (= (road-length city-loc-8 city-loc-87) 18)
  ; 469,415 -> 368,520
  (road city-loc-87 city-loc-21)
  (= (road-length city-loc-87 city-loc-21) 15)
  ; 368,520 -> 469,415
  (road city-loc-21 city-loc-87)
  (= (road-length city-loc-21 city-loc-87) 15)
  ; 469,415 -> 365,392
  (road city-loc-87 city-loc-51)
  (= (road-length city-loc-87 city-loc-51) 11)
  ; 365,392 -> 469,415
  (road city-loc-51 city-loc-87)
  (= (road-length city-loc-51 city-loc-87) 11)
  ; 719,809 -> 787,667
  (road city-loc-88 city-loc-4)
  (= (road-length city-loc-88 city-loc-4) 16)
  ; 787,667 -> 719,809
  (road city-loc-4 city-loc-88)
  (= (road-length city-loc-4 city-loc-88) 16)
  ; 719,809 -> 681,940
  (road city-loc-88 city-loc-37)
  (= (road-length city-loc-88 city-loc-37) 14)
  ; 681,940 -> 719,809
  (road city-loc-37 city-loc-88)
  (= (road-length city-loc-37 city-loc-88) 14)
  ; 719,809 -> 680,662
  (road city-loc-88 city-loc-39)
  (= (road-length city-loc-88 city-loc-39) 16)
  ; 680,662 -> 719,809
  (road city-loc-39 city-loc-88)
  (= (road-length city-loc-39 city-loc-88) 16)
  ; 719,809 -> 797,884
  (road city-loc-88 city-loc-42)
  (= (road-length city-loc-88 city-loc-42) 11)
  ; 797,884 -> 719,809
  (road city-loc-42 city-loc-88)
  (= (road-length city-loc-42 city-loc-88) 11)
  ; 719,809 -> 861,794
  (road city-loc-88 city-loc-66)
  (= (road-length city-loc-88 city-loc-66) 15)
  ; 861,794 -> 719,809
  (road city-loc-66 city-loc-88)
  (= (road-length city-loc-66 city-loc-88) 15)
  ; 90,1446 -> 185,1385
  (road city-loc-89 city-loc-5)
  (= (road-length city-loc-89 city-loc-5) 12)
  ; 185,1385 -> 90,1446
  (road city-loc-5 city-loc-89)
  (= (road-length city-loc-5 city-loc-89) 12)
  ; 90,1446 -> 97,1314
  (road city-loc-89 city-loc-70)
  (= (road-length city-loc-89 city-loc-70) 14)
  ; 97,1314 -> 90,1446
  (road city-loc-70 city-loc-89)
  (= (road-length city-loc-70 city-loc-89) 14)
  ; 463,117 -> 525,253
  (road city-loc-90 city-loc-8)
  (= (road-length city-loc-90 city-loc-8) 15)
  ; 525,253 -> 463,117
  (road city-loc-8 city-loc-90)
  (= (road-length city-loc-8 city-loc-90) 15)
  ; 463,117 -> 522,27
  (road city-loc-90 city-loc-48)
  (= (road-length city-loc-90 city-loc-48) 11)
  ; 522,27 -> 463,117
  (road city-loc-48 city-loc-90)
  (= (road-length city-loc-48 city-loc-90) 11)
  ; 463,117 -> 319,103
  (road city-loc-90 city-loc-61)
  (= (road-length city-loc-90 city-loc-61) 15)
  ; 319,103 -> 463,117
  (road city-loc-61 city-loc-90)
  (= (road-length city-loc-61 city-loc-90) 15)
  ; 463,117 -> 634,90
  (road city-loc-90 city-loc-79)
  (= (road-length city-loc-90 city-loc-79) 18)
  ; 634,90 -> 463,117
  (road city-loc-79 city-loc-90)
  (= (road-length city-loc-79 city-loc-90) 18)
  ; 999,1392 -> 1004,1229
  (road city-loc-91 city-loc-33)
  (= (road-length city-loc-91 city-loc-33) 17)
  ; 1004,1229 -> 999,1392
  (road city-loc-33 city-loc-91)
  (= (road-length city-loc-33 city-loc-91) 17)
  ; 999,1392 -> 1090,1334
  (road city-loc-91 city-loc-63)
  (= (road-length city-loc-91 city-loc-63) 11)
  ; 1090,1334 -> 999,1392
  (road city-loc-63 city-loc-91)
  (= (road-length city-loc-63 city-loc-91) 11)
  ; 1336,25 -> 1463,139
  (road city-loc-92 city-loc-40)
  (= (road-length city-loc-92 city-loc-40) 18)
  ; 1463,139 -> 1336,25
  (road city-loc-40 city-loc-92)
  (= (road-length city-loc-40 city-loc-92) 18)
  ; 1336,25 -> 1277,146
  (road city-loc-92 city-loc-67)
  (= (road-length city-loc-92 city-loc-67) 14)
  ; 1277,146 -> 1336,25
  (road city-loc-67 city-loc-92)
  (= (road-length city-loc-67 city-loc-92) 14)
  ; 1282,1494 -> 1352,1375
  (road city-loc-93 city-loc-7)
  (= (road-length city-loc-93 city-loc-7) 14)
  ; 1352,1375 -> 1282,1494
  (road city-loc-7 city-loc-93)
  (= (road-length city-loc-7 city-loc-93) 14)
  ; 1282,1494 -> 1229,1409
  (road city-loc-93 city-loc-44)
  (= (road-length city-loc-93 city-loc-44) 10)
  ; 1229,1409 -> 1282,1494
  (road city-loc-44 city-loc-93)
  (= (road-length city-loc-44 city-loc-93) 10)
  ; 9,1076 -> 103,994
  (road city-loc-94 city-loc-29)
  (= (road-length city-loc-94 city-loc-29) 13)
  ; 103,994 -> 9,1076
  (road city-loc-29 city-loc-94)
  (= (road-length city-loc-29 city-loc-94) 13)
  ; 890,1312 -> 772,1246
  (road city-loc-95 city-loc-17)
  (= (road-length city-loc-95 city-loc-17) 14)
  ; 772,1246 -> 890,1312
  (road city-loc-17 city-loc-95)
  (= (road-length city-loc-17 city-loc-95) 14)
  ; 890,1312 -> 1004,1229
  (road city-loc-95 city-loc-33)
  (= (road-length city-loc-95 city-loc-33) 15)
  ; 1004,1229 -> 890,1312
  (road city-loc-33 city-loc-95)
  (= (road-length city-loc-33 city-loc-95) 15)
  ; 890,1312 -> 911,1154
  (road city-loc-95 city-loc-58)
  (= (road-length city-loc-95 city-loc-58) 16)
  ; 911,1154 -> 890,1312
  (road city-loc-58 city-loc-95)
  (= (road-length city-loc-58 city-loc-95) 16)
  ; 890,1312 -> 787,1366
  (road city-loc-95 city-loc-74)
  (= (road-length city-loc-95 city-loc-74) 12)
  ; 787,1366 -> 890,1312
  (road city-loc-74 city-loc-95)
  (= (road-length city-loc-74 city-loc-95) 12)
  ; 890,1312 -> 999,1392
  (road city-loc-95 city-loc-91)
  (= (road-length city-loc-95 city-loc-91) 14)
  ; 999,1392 -> 890,1312
  (road city-loc-91 city-loc-95)
  (= (road-length city-loc-91 city-loc-95) 14)
  ; 109,501 -> 41,599
  (road city-loc-96 city-loc-14)
  (= (road-length city-loc-96 city-loc-14) 12)
  ; 41,599 -> 109,501
  (road city-loc-14 city-loc-96)
  (= (road-length city-loc-14 city-loc-96) 12)
  ; 109,501 -> 12,382
  (road city-loc-96 city-loc-25)
  (= (road-length city-loc-96 city-loc-25) 16)
  ; 12,382 -> 109,501
  (road city-loc-25 city-loc-96)
  (= (road-length city-loc-25 city-loc-96) 16)
  ; 109,501 -> 214,403
  (road city-loc-96 city-loc-28)
  (= (road-length city-loc-96 city-loc-28) 15)
  ; 214,403 -> 109,501
  (road city-loc-28 city-loc-96)
  (= (road-length city-loc-28 city-loc-96) 15)
  ; 109,501 -> 228,503
  (road city-loc-96 city-loc-81)
  (= (road-length city-loc-96 city-loc-81) 12)
  ; 228,503 -> 109,501
  (road city-loc-81 city-loc-96)
  (= (road-length city-loc-81 city-loc-96) 12)
  ; 478,547 -> 368,520
  (road city-loc-97 city-loc-21)
  (= (road-length city-loc-97 city-loc-21) 12)
  ; 368,520 -> 478,547
  (road city-loc-21 city-loc-97)
  (= (road-length city-loc-21 city-loc-97) 12)
  ; 478,547 -> 558,631
  (road city-loc-97 city-loc-32)
  (= (road-length city-loc-97 city-loc-32) 12)
  ; 558,631 -> 478,547
  (road city-loc-32 city-loc-97)
  (= (road-length city-loc-32 city-loc-97) 12)
  ; 478,547 -> 435,683
  (road city-loc-97 city-loc-41)
  (= (road-length city-loc-97 city-loc-41) 15)
  ; 435,683 -> 478,547
  (road city-loc-41 city-loc-97)
  (= (road-length city-loc-41 city-loc-97) 15)
  ; 478,547 -> 469,415
  (road city-loc-97 city-loc-87)
  (= (road-length city-loc-97 city-loc-87) 14)
  ; 469,415 -> 478,547
  (road city-loc-87 city-loc-97)
  (= (road-length city-loc-87 city-loc-97) 14)
  ; 1275,797 -> 1311,893
  (road city-loc-98 city-loc-2)
  (= (road-length city-loc-98 city-loc-2) 11)
  ; 1311,893 -> 1275,797
  (road city-loc-2 city-loc-98)
  (= (road-length city-loc-2 city-loc-98) 11)
  ; 1275,797 -> 1419,783
  (road city-loc-98 city-loc-11)
  (= (road-length city-loc-98 city-loc-11) 15)
  ; 1419,783 -> 1275,797
  (road city-loc-11 city-loc-98)
  (= (road-length city-loc-11 city-loc-98) 15)
  ; 1275,797 -> 1386,689
  (road city-loc-98 city-loc-26)
  (= (road-length city-loc-98 city-loc-26) 16)
  ; 1386,689 -> 1275,797
  (road city-loc-26 city-loc-98)
  (= (road-length city-loc-26 city-loc-98) 16)
  ; 1275,797 -> 1133,787
  (road city-loc-98 city-loc-47)
  (= (road-length city-loc-98 city-loc-47) 15)
  ; 1133,787 -> 1275,797
  (road city-loc-47 city-loc-98)
  (= (road-length city-loc-47 city-loc-98) 15)
  ; 1275,797 -> 1199,670
  (road city-loc-98 city-loc-50)
  (= (road-length city-loc-98 city-loc-50) 15)
  ; 1199,670 -> 1275,797
  (road city-loc-50 city-loc-98)
  (= (road-length city-loc-50 city-loc-98) 15)
  ; 1446,1141 -> 1336,1272
  (road city-loc-99 city-loc-46)
  (= (road-length city-loc-99 city-loc-46) 18)
  ; 1336,1272 -> 1446,1141
  (road city-loc-46 city-loc-99)
  (= (road-length city-loc-46 city-loc-99) 18)
  ; 1446,1141 -> 1436,1246
  (road city-loc-99 city-loc-60)
  (= (road-length city-loc-99 city-loc-60) 11)
  ; 1436,1246 -> 1446,1141
  (road city-loc-60 city-loc-99)
  (= (road-length city-loc-60 city-loc-99) 11)
  ; 1446,1141 -> 1425,988
  (road city-loc-99 city-loc-69)
  (= (road-length city-loc-99 city-loc-69) 16)
  ; 1425,988 -> 1446,1141
  (road city-loc-69 city-loc-99)
  (= (road-length city-loc-69 city-loc-99) 16)
  ; 328,1095 -> 199,1034
  (road city-loc-100 city-loc-3)
  (= (road-length city-loc-100 city-loc-3) 15)
  ; 199,1034 -> 328,1095
  (road city-loc-3 city-loc-100)
  (= (road-length city-loc-3 city-loc-100) 15)
  ; 328,1095 -> 438,1108
  (road city-loc-100 city-loc-27)
  (= (road-length city-loc-100 city-loc-27) 12)
  ; 438,1108 -> 328,1095
  (road city-loc-27 city-loc-100)
  (= (road-length city-loc-27 city-loc-100) 12)
  ; 714,3 -> 756,105
  (road city-loc-101 city-loc-15)
  (= (road-length city-loc-101 city-loc-15) 11)
  ; 756,105 -> 714,3
  (road city-loc-15 city-loc-101)
  (= (road-length city-loc-15 city-loc-101) 11)
  ; 714,3 -> 634,90
  (road city-loc-101 city-loc-79)
  (= (road-length city-loc-101 city-loc-79) 12)
  ; 634,90 -> 714,3
  (road city-loc-79 city-loc-101)
  (= (road-length city-loc-79 city-loc-101) 12)
  ; 296,1419 -> 185,1385
  (road city-loc-102 city-loc-5)
  (= (road-length city-loc-102 city-loc-5) 12)
  ; 185,1385 -> 296,1419
  (road city-loc-5 city-loc-102)
  (= (road-length city-loc-5 city-loc-102) 12)
  ; 296,1419 -> 266,1298
  (road city-loc-102 city-loc-18)
  (= (road-length city-loc-102 city-loc-18) 13)
  ; 266,1298 -> 296,1419
  (road city-loc-18 city-loc-102)
  (= (road-length city-loc-18 city-loc-102) 13)
  ; 296,1419 -> 384,1268
  (road city-loc-102 city-loc-30)
  (= (road-length city-loc-102 city-loc-30) 18)
  ; 384,1268 -> 296,1419
  (road city-loc-30 city-loc-102)
  (= (road-length city-loc-30 city-loc-102) 18)
  ; 296,1419 -> 445,1444
  (road city-loc-102 city-loc-57)
  (= (road-length city-loc-102 city-loc-57) 16)
  ; 445,1444 -> 296,1419
  (road city-loc-57 city-loc-102)
  (= (road-length city-loc-57 city-loc-102) 16)
  ; 114,1158 -> 199,1034
  (road city-loc-103 city-loc-3)
  (= (road-length city-loc-103 city-loc-3) 15)
  ; 199,1034 -> 114,1158
  (road city-loc-3 city-loc-103)
  (= (road-length city-loc-3 city-loc-103) 15)
  ; 114,1158 -> 103,994
  (road city-loc-103 city-loc-29)
  (= (road-length city-loc-103 city-loc-29) 17)
  ; 103,994 -> 114,1158
  (road city-loc-29 city-loc-103)
  (= (road-length city-loc-29 city-loc-103) 17)
  ; 114,1158 -> 97,1314
  (road city-loc-103 city-loc-70)
  (= (road-length city-loc-103 city-loc-70) 16)
  ; 97,1314 -> 114,1158
  (road city-loc-70 city-loc-103)
  (= (road-length city-loc-70 city-loc-103) 16)
  ; 114,1158 -> 9,1076
  (road city-loc-103 city-loc-94)
  (= (road-length city-loc-103 city-loc-94) 14)
  ; 9,1076 -> 114,1158
  (road city-loc-94 city-loc-103)
  (= (road-length city-loc-94 city-loc-103) 14)
  ; 917,561 -> 787,667
  (road city-loc-104 city-loc-4)
  (= (road-length city-loc-104 city-loc-4) 17)
  ; 787,667 -> 917,561
  (road city-loc-4 city-loc-104)
  (= (road-length city-loc-4 city-loc-104) 17)
  ; 917,561 -> 930,715
  (road city-loc-104 city-loc-10)
  (= (road-length city-loc-104 city-loc-10) 16)
  ; 930,715 -> 917,561
  (road city-loc-10 city-loc-104)
  (= (road-length city-loc-10 city-loc-104) 16)
  ; 917,561 -> 845,472
  (road city-loc-104 city-loc-43)
  (= (road-length city-loc-104 city-loc-43) 12)
  ; 845,472 -> 917,561
  (road city-loc-43 city-loc-104)
  (= (road-length city-loc-43 city-loc-104) 12)
  ; 917,561 -> 1047,566
  (road city-loc-104 city-loc-54)
  (= (road-length city-loc-104 city-loc-54) 13)
  ; 1047,566 -> 917,561
  (road city-loc-54 city-loc-104)
  (= (road-length city-loc-54 city-loc-104) 13)
  ; 917,561 -> 1024,453
  (road city-loc-104 city-loc-64)
  (= (road-length city-loc-104 city-loc-64) 16)
  ; 1024,453 -> 917,561
  (road city-loc-64 city-loc-104)
  (= (road-length city-loc-64 city-loc-104) 16)
  ; 881,48 -> 756,105
  (road city-loc-105 city-loc-15)
  (= (road-length city-loc-105 city-loc-15) 14)
  ; 756,105 -> 881,48
  (road city-loc-15 city-loc-105)
  (= (road-length city-loc-15 city-loc-105) 14)
  ; 881,48 -> 878,169
  (road city-loc-105 city-loc-56)
  (= (road-length city-loc-105 city-loc-56) 13)
  ; 878,169 -> 881,48
  (road city-loc-56 city-loc-105)
  (= (road-length city-loc-56 city-loc-105) 13)
  ; 881,48 -> 1049,73
  (road city-loc-105 city-loc-76)
  (= (road-length city-loc-105 city-loc-76) 17)
  ; 1049,73 -> 881,48
  (road city-loc-76 city-loc-105)
  (= (road-length city-loc-76 city-loc-105) 17)
  ; 881,48 -> 714,3
  (road city-loc-105 city-loc-101)
  (= (road-length city-loc-105 city-loc-101) 18)
  ; 714,3 -> 881,48
  (road city-loc-101 city-loc-105)
  (= (road-length city-loc-101 city-loc-105) 18)
  ; 134,704 -> 268,716
  (road city-loc-106 city-loc-1)
  (= (road-length city-loc-106 city-loc-1) 14)
  ; 268,716 -> 134,704
  (road city-loc-1 city-loc-106)
  (= (road-length city-loc-1 city-loc-106) 14)
  ; 134,704 -> 128,825
  (road city-loc-106 city-loc-13)
  (= (road-length city-loc-106 city-loc-13) 13)
  ; 128,825 -> 134,704
  (road city-loc-13 city-loc-106)
  (= (road-length city-loc-13 city-loc-106) 13)
  ; 134,704 -> 41,599
  (road city-loc-106 city-loc-14)
  (= (road-length city-loc-106 city-loc-14) 14)
  ; 41,599 -> 134,704
  (road city-loc-14 city-loc-106)
  (= (road-length city-loc-14 city-loc-106) 14)
  ; 1074,1475 -> 1229,1409
  (road city-loc-107 city-loc-44)
  (= (road-length city-loc-107 city-loc-44) 17)
  ; 1229,1409 -> 1074,1475
  (road city-loc-44 city-loc-107)
  (= (road-length city-loc-44 city-loc-107) 17)
  ; 1074,1475 -> 1090,1334
  (road city-loc-107 city-loc-63)
  (= (road-length city-loc-107 city-loc-63) 15)
  ; 1090,1334 -> 1074,1475
  (road city-loc-63 city-loc-107)
  (= (road-length city-loc-63 city-loc-107) 15)
  ; 1074,1475 -> 999,1392
  (road city-loc-107 city-loc-91)
  (= (road-length city-loc-107 city-loc-91) 12)
  ; 999,1392 -> 1074,1475
  (road city-loc-91 city-loc-107)
  (= (road-length city-loc-91 city-loc-107) 12)
  ; 672,1208 -> 772,1246
  (road city-loc-108 city-loc-17)
  (= (road-length city-loc-108 city-loc-17) 11)
  ; 772,1246 -> 672,1208
  (road city-loc-17 city-loc-108)
  (= (road-length city-loc-17 city-loc-108) 11)
  ; 672,1208 -> 573,1320
  (road city-loc-108 city-loc-55)
  (= (road-length city-loc-108 city-loc-55) 15)
  ; 573,1320 -> 672,1208
  (road city-loc-55 city-loc-108)
  (= (road-length city-loc-55 city-loc-108) 15)
  ; 672,1208 -> 552,1154
  (road city-loc-108 city-loc-65)
  (= (road-length city-loc-108 city-loc-65) 14)
  ; 552,1154 -> 672,1208
  (road city-loc-65 city-loc-108)
  (= (road-length city-loc-65 city-loc-108) 14)
  ; 31,1219 -> 97,1314
  (road city-loc-109 city-loc-70)
  (= (road-length city-loc-109 city-loc-70) 12)
  ; 97,1314 -> 31,1219
  (road city-loc-70 city-loc-109)
  (= (road-length city-loc-70 city-loc-109) 12)
  ; 31,1219 -> 9,1076
  (road city-loc-109 city-loc-94)
  (= (road-length city-loc-109 city-loc-94) 15)
  ; 9,1076 -> 31,1219
  (road city-loc-94 city-loc-109)
  (= (road-length city-loc-94 city-loc-109) 15)
  ; 31,1219 -> 114,1158
  (road city-loc-109 city-loc-103)
  (= (road-length city-loc-109 city-loc-103) 11)
  ; 114,1158 -> 31,1219
  (road city-loc-103 city-loc-109)
  (= (road-length city-loc-103 city-loc-109) 11)
  ; 719,1466 -> 787,1366
  (road city-loc-110 city-loc-74)
  (= (road-length city-loc-110 city-loc-74) 13)
  ; 787,1366 -> 719,1466
  (road city-loc-74 city-loc-110)
  (= (road-length city-loc-74 city-loc-110) 13)
  ; 1475,271 -> 1463,139
  (road city-loc-111 city-loc-40)
  (= (road-length city-loc-111 city-loc-40) 14)
  ; 1463,139 -> 1475,271
  (road city-loc-40 city-loc-111)
  (= (road-length city-loc-40 city-loc-111) 14)
  ; 1475,271 -> 1328,276
  (road city-loc-111 city-loc-84)
  (= (road-length city-loc-111 city-loc-84) 15)
  ; 1328,276 -> 1475,271
  (road city-loc-84 city-loc-111)
  (= (road-length city-loc-84 city-loc-111) 15)
  (at package-1 city-loc-12)
  (at package-2 city-loc-27)
  (at package-3 city-loc-105)
  (at package-4 city-loc-18)
  (at package-5 city-loc-91)
  (at package-6 city-loc-17)
  (at package-7 city-loc-100)
  (at package-8 city-loc-15)
  (at package-9 city-loc-92)
  (at package-10 city-loc-89)
  (at package-11 city-loc-30)
  (at package-12 city-loc-97)
  (at package-13 city-loc-84)
  (at package-14 city-loc-98)
  (at package-15 city-loc-27)
  (at package-16 city-loc-85)
  (at package-17 city-loc-83)
  (at package-18 city-loc-73)
  (at package-19 city-loc-63)
  (at package-20 city-loc-14)
  (at package-21 city-loc-49)
  (at package-22 city-loc-93)
  (at package-23 city-loc-60)
  (at package-24 city-loc-66)
  (at package-25 city-loc-27)
  (at package-26 city-loc-51)
  (at package-27 city-loc-31)
  (at package-28 city-loc-17)
  (at package-29 city-loc-15)
  (at package-30 city-loc-78)
  (at package-31 city-loc-51)
  (at package-32 city-loc-4)
  (at package-33 city-loc-69)
  (at package-34 city-loc-70)
  (at package-35 city-loc-35)
  (at package-36 city-loc-89)
  (at package-37 city-loc-92)
  (at package-38 city-loc-58)
  (at package-39 city-loc-16)
  (at package-40 city-loc-7)
  (at package-41 city-loc-100)
  (at package-42 city-loc-48)
  (at package-43 city-loc-17)
  (at package-44 city-loc-92)
  (at package-45 city-loc-18)
  (at package-46 city-loc-86)
  (at package-47 city-loc-92)
  (at package-48 city-loc-96)
  (at package-49 city-loc-30)
  (at package-50 city-loc-50)
  (at package-51 city-loc-55)
  (at package-52 city-loc-36)
  (at package-53 city-loc-1)
  (at package-54 city-loc-67)
  (at package-55 city-loc-75)
  (at package-56 city-loc-64)
  (at package-57 city-loc-41)
  (at package-58 city-loc-47)
  (at package-59 city-loc-14)
  (at package-60 city-loc-43)
  (at package-61 city-loc-66)
  (at package-62 city-loc-23)
  (at package-63 city-loc-82)
  (at package-64 city-loc-69)
  (at package-65 city-loc-25)
  (at package-66 city-loc-56)
  (at package-67 city-loc-111)
  (at package-68 city-loc-74)
  (at package-69 city-loc-76)
  (at package-70 city-loc-19)
  (at package-71 city-loc-34)
  (at package-72 city-loc-19)
  (at package-73 city-loc-44)
  (at package-74 city-loc-67)
  (at package-75 city-loc-80)
  (at package-76 city-loc-94)
  (at package-77 city-loc-100)
  (at package-78 city-loc-99)
  (at package-79 city-loc-5)
  (at package-80 city-loc-34)
  (at package-81 city-loc-102)
  (at package-82 city-loc-56)
  (at package-83 city-loc-47)
  (at package-84 city-loc-62)
  (at package-85 city-loc-71)
  (at package-86 city-loc-58)
  (at package-87 city-loc-55)
  (at package-88 city-loc-79)
  (at package-89 city-loc-70)
  (at package-90 city-loc-67)
  (at package-91 city-loc-50)
  (at package-92 city-loc-47)
  (at package-93 city-loc-31)
  (at package-94 city-loc-72)
  (at package-95 city-loc-26)
  (at package-96 city-loc-96)
  (at package-97 city-loc-17)
  (at package-98 city-loc-23)
  (at package-99 city-loc-29)
  (at package-100 city-loc-95)
  (at package-101 city-loc-71)
  (at package-102 city-loc-45)
  (at package-103 city-loc-78)
  (at package-104 city-loc-100)
  (at package-105 city-loc-21)
  (at package-106 city-loc-88)
  (at package-107 city-loc-25)
  (at package-108 city-loc-109)
  (at package-109 city-loc-12)
  (at package-110 city-loc-29)
  (at package-111 city-loc-68)
  (at truck-1 city-loc-20)
  (capacity truck-1 capacity-4)
  (at truck-2 city-loc-91)
  (capacity truck-2 capacity-2)
  (at truck-3 city-loc-50)
  (capacity truck-3 capacity-2)
  (at truck-4 city-loc-13)
  (capacity truck-4 capacity-2)
  (at truck-5 city-loc-94)
  (capacity truck-5 capacity-3)
  (at truck-6 city-loc-21)
  (capacity truck-6 capacity-2)
  (at truck-7 city-loc-38)
  (capacity truck-7 capacity-4)
 )
 (:goal (and
  (at package-1 city-loc-47)
  (at package-2 city-loc-32)
  (at package-3 city-loc-37)
  (at package-4 city-loc-45)
  (at package-5 city-loc-111)
  (at package-6 city-loc-49)
  (at package-7 city-loc-51)
  (at package-8 city-loc-73)
  (at package-9 city-loc-58)
  (at package-10 city-loc-4)
  (at package-11 city-loc-18)
  (at package-12 city-loc-76)
  (at package-13 city-loc-58)
  (at package-14 city-loc-41)
  (at package-15 city-loc-110)
  (at package-16 city-loc-35)
  (at package-17 city-loc-18)
  (at package-18 city-loc-34)
  (at package-19 city-loc-6)
  (at package-20 city-loc-109)
  (at package-21 city-loc-18)
  (at package-22 city-loc-58)
  (at package-23 city-loc-50)
  (at package-24 city-loc-26)
  (at package-25 city-loc-80)
  (at package-26 city-loc-37)
  (at package-27 city-loc-76)
  (at package-28 city-loc-85)
  (at package-29 city-loc-52)
  (at package-30 city-loc-95)
  (at package-31 city-loc-20)
  (at package-32 city-loc-39)
  (at package-33 city-loc-29)
  (at package-34 city-loc-68)
  (at package-35 city-loc-62)
  (at package-36 city-loc-22)
  (at package-37 city-loc-23)
  (at package-38 city-loc-77)
  (at package-39 city-loc-12)
  (at package-40 city-loc-35)
  (at package-41 city-loc-28)
  (at package-42 city-loc-102)
  (at package-43 city-loc-111)
  (at package-44 city-loc-26)
  (at package-45 city-loc-111)
  (at package-46 city-loc-106)
  (at package-47 city-loc-109)
  (at package-48 city-loc-64)
  (at package-49 city-loc-23)
  (at package-50 city-loc-45)
  (at package-51 city-loc-70)
  (at package-52 city-loc-32)
  (at package-53 city-loc-103)
  (at package-54 city-loc-29)
  (at package-55 city-loc-1)
  (at package-56 city-loc-76)
  (at package-57 city-loc-24)
  (at package-58 city-loc-62)
  (at package-59 city-loc-70)
  (at package-60 city-loc-24)
  (at package-61 city-loc-74)
  (at package-62 city-loc-43)
  (at package-63 city-loc-94)
  (at package-64 city-loc-90)
  (at package-65 city-loc-34)
  (at package-66 city-loc-65)
  (at package-67 city-loc-8)
  (at package-68 city-loc-53)
  (at package-69 city-loc-33)
  (at package-70 city-loc-42)
  (at package-71 city-loc-49)
  (at package-72 city-loc-85)
  (at package-73 city-loc-24)
  (at package-74 city-loc-85)
  (at package-75 city-loc-23)
  (at package-76 city-loc-53)
  (at package-77 city-loc-48)
  (at package-78 city-loc-40)
  (at package-79 city-loc-22)
  (at package-80 city-loc-86)
  (at package-81 city-loc-52)
  (at package-82 city-loc-19)
  (at package-83 city-loc-23)
  (at package-84 city-loc-35)
  (at package-85 city-loc-70)
  (at package-86 city-loc-41)
  (at package-87 city-loc-89)
  (at package-88 city-loc-69)
  (at package-89 city-loc-19)
  (at package-90 city-loc-30)
  (at package-91 city-loc-59)
  (at package-92 city-loc-8)
  (at package-93 city-loc-44)
  (at package-94 city-loc-82)
  (at package-95 city-loc-23)
  (at package-96 city-loc-85)
  (at package-97 city-loc-50)
  (at package-98 city-loc-99)
  (at package-99 city-loc-90)
  (at package-100 city-loc-74)
  (at package-101 city-loc-38)
  (at package-102 city-loc-89)
  (at package-103 city-loc-53)
  (at package-104 city-loc-94)
  (at package-105 city-loc-61)
  (at package-106 city-loc-5)
  (at package-107 city-loc-20)
  (at package-108 city-loc-16)
  (at package-109 city-loc-18)
  (at package-110 city-loc-35)
  (at package-111 city-loc-29)
 ))
 (:metric minimize (total-cost))
)
