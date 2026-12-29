; Transport city-sequential-163nodes-1000size-3degree-100mindistance-10trucks-163packages-4seed

(define (problem transport-city-sequential-163nodes-1000size-3degree-100mindistance-10trucks-163packages-4seed)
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
  city-loc-112 - location
  city-loc-113 - location
  city-loc-114 - location
  city-loc-115 - location
  city-loc-116 - location
  city-loc-117 - location
  city-loc-118 - location
  city-loc-119 - location
  city-loc-120 - location
  city-loc-121 - location
  city-loc-122 - location
  city-loc-123 - location
  city-loc-124 - location
  city-loc-125 - location
  city-loc-126 - location
  city-loc-127 - location
  city-loc-128 - location
  city-loc-129 - location
  city-loc-130 - location
  city-loc-131 - location
  city-loc-132 - location
  city-loc-133 - location
  city-loc-134 - location
  city-loc-135 - location
  city-loc-136 - location
  city-loc-137 - location
  city-loc-138 - location
  city-loc-139 - location
  city-loc-140 - location
  city-loc-141 - location
  city-loc-142 - location
  city-loc-143 - location
  city-loc-144 - location
  city-loc-145 - location
  city-loc-146 - location
  city-loc-147 - location
  city-loc-148 - location
  city-loc-149 - location
  city-loc-150 - location
  city-loc-151 - location
  city-loc-152 - location
  city-loc-153 - location
  city-loc-154 - location
  city-loc-155 - location
  city-loc-156 - location
  city-loc-157 - location
  city-loc-158 - location
  city-loc-159 - location
  city-loc-160 - location
  city-loc-161 - location
  city-loc-162 - location
  city-loc-163 - location
  truck-1 - vehicle
  truck-2 - vehicle
  truck-3 - vehicle
  truck-4 - vehicle
  truck-5 - vehicle
  truck-6 - vehicle
  truck-7 - vehicle
  truck-8 - vehicle
  truck-9 - vehicle
  truck-10 - vehicle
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
  package-112 - package
  package-113 - package
  package-114 - package
  package-115 - package
  package-116 - package
  package-117 - package
  package-118 - package
  package-119 - package
  package-120 - package
  package-121 - package
  package-122 - package
  package-123 - package
  package-124 - package
  package-125 - package
  package-126 - package
  package-127 - package
  package-128 - package
  package-129 - package
  package-130 - package
  package-131 - package
  package-132 - package
  package-133 - package
  package-134 - package
  package-135 - package
  package-136 - package
  package-137 - package
  package-138 - package
  package-139 - package
  package-140 - package
  package-141 - package
  package-142 - package
  package-143 - package
  package-144 - package
  package-145 - package
  package-146 - package
  package-147 - package
  package-148 - package
  package-149 - package
  package-150 - package
  package-151 - package
  package-152 - package
  package-153 - package
  package-154 - package
  package-155 - package
  package-156 - package
  package-157 - package
  package-158 - package
  package-159 - package
  package-160 - package
  package-161 - package
  package-162 - package
  package-163 - package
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
  ; 1826,1556 -> 1726,1673
  (road city-loc-3 city-loc-1)
  (= (road-length city-loc-3 city-loc-1) 16)
  ; 1726,1673 -> 1826,1556
  (road city-loc-1 city-loc-3)
  (= (road-length city-loc-1 city-loc-3) 16)
  ; 712,1517 -> 856,1502
  (road city-loc-8 city-loc-5)
  (= (road-length city-loc-8 city-loc-5) 15)
  ; 856,1502 -> 712,1517
  (road city-loc-5 city-loc-8)
  (= (road-length city-loc-5 city-loc-8) 15)
  ; 1497,619 -> 1516,514
  (road city-loc-9 city-loc-4)
  (= (road-length city-loc-9 city-loc-4) 11)
  ; 1516,514 -> 1497,619
  (road city-loc-4 city-loc-9)
  (= (road-length city-loc-4 city-loc-9) 11)
  ; 956,1510 -> 856,1502
  (road city-loc-10 city-loc-5)
  (= (road-length city-loc-10 city-loc-5) 10)
  ; 856,1502 -> 956,1510
  (road city-loc-5 city-loc-10)
  (= (road-length city-loc-5 city-loc-10) 10)
  ; 1987,1683 -> 1826,1556
  (road city-loc-12 city-loc-3)
  (= (road-length city-loc-12 city-loc-3) 21)
  ; 1826,1556 -> 1987,1683
  (road city-loc-3 city-loc-12)
  (= (road-length city-loc-3 city-loc-12) 21)
  ; 1302,1441 -> 1196,1341
  (road city-loc-23 city-loc-11)
  (= (road-length city-loc-23 city-loc-11) 15)
  ; 1196,1341 -> 1302,1441
  (road city-loc-11 city-loc-23)
  (= (road-length city-loc-11 city-loc-23) 15)
  ; 1627,1554 -> 1726,1673
  (road city-loc-25 city-loc-1)
  (= (road-length city-loc-25 city-loc-1) 16)
  ; 1726,1673 -> 1627,1554
  (road city-loc-1 city-loc-25)
  (= (road-length city-loc-1 city-loc-25) 16)
  ; 1627,1554 -> 1826,1556
  (road city-loc-25 city-loc-3)
  (= (road-length city-loc-25 city-loc-3) 20)
  ; 1826,1556 -> 1627,1554
  (road city-loc-3 city-loc-25)
  (= (road-length city-loc-3 city-loc-25) 20)
  ; 1107,98 -> 959,208
  (road city-loc-27 city-loc-2)
  (= (road-length city-loc-27 city-loc-2) 19)
  ; 959,208 -> 1107,98
  (road city-loc-2 city-loc-27)
  (= (road-length city-loc-2 city-loc-27) 19)
  ; 654,1747 -> 759,1793
  (road city-loc-31 city-loc-30)
  (= (road-length city-loc-31 city-loc-30) 12)
  ; 759,1793 -> 654,1747
  (road city-loc-30 city-loc-31)
  (= (road-length city-loc-30 city-loc-31) 12)
  ; 358,1834 -> 473,1911
  (road city-loc-34 city-loc-20)
  (= (road-length city-loc-34 city-loc-20) 14)
  ; 473,1911 -> 358,1834
  (road city-loc-20 city-loc-34)
  (= (road-length city-loc-20 city-loc-34) 14)
  ; 358,1834 -> 423,1679
  (road city-loc-34 city-loc-33)
  (= (road-length city-loc-34 city-loc-33) 17)
  ; 423,1679 -> 358,1834
  (road city-loc-33 city-loc-34)
  (= (road-length city-loc-33 city-loc-34) 17)
  ; 1207,134 -> 1107,98
  (road city-loc-35 city-loc-27)
  (= (road-length city-loc-35 city-loc-27) 11)
  ; 1107,98 -> 1207,134
  (road city-loc-27 city-loc-35)
  (= (road-length city-loc-27 city-loc-35) 11)
  ; 2067,466 -> 1959,589
  (road city-loc-36 city-loc-18)
  (= (road-length city-loc-36 city-loc-18) 17)
  ; 1959,589 -> 2067,466
  (road city-loc-18 city-loc-36)
  (= (road-length city-loc-18 city-loc-36) 17)
  ; 357,1588 -> 423,1679
  (road city-loc-38 city-loc-33)
  (= (road-length city-loc-38 city-loc-33) 12)
  ; 423,1679 -> 357,1588
  (road city-loc-33 city-loc-38)
  (= (road-length city-loc-33 city-loc-38) 12)
  ; 2030,1991 -> 2140,2074
  (road city-loc-41 city-loc-17)
  (= (road-length city-loc-41 city-loc-17) 14)
  ; 2140,2074 -> 2030,1991
  (road city-loc-17 city-loc-41)
  (= (road-length city-loc-17 city-loc-41) 14)
  ; 1070,1318 -> 1196,1341
  (road city-loc-43 city-loc-11)
  (= (road-length city-loc-43 city-loc-11) 13)
  ; 1196,1341 -> 1070,1318
  (road city-loc-11 city-loc-43)
  (= (road-length city-loc-11 city-loc-43) 13)
  ; 1452,1378 -> 1302,1441
  (road city-loc-44 city-loc-23)
  (= (road-length city-loc-44 city-loc-23) 17)
  ; 1302,1441 -> 1452,1378
  (road city-loc-23 city-loc-44)
  (= (road-length city-loc-23 city-loc-44) 17)
  ; 1058,778 -> 925,838
  (road city-loc-45 city-loc-29)
  (= (road-length city-loc-45 city-loc-29) 15)
  ; 925,838 -> 1058,778
  (road city-loc-29 city-loc-45)
  (= (road-length city-loc-29 city-loc-45) 15)
  ; 608,2217 -> 535,2118
  (road city-loc-46 city-loc-21)
  (= (road-length city-loc-46 city-loc-21) 13)
  ; 535,2118 -> 608,2217
  (road city-loc-21 city-loc-46)
  (= (road-length city-loc-21 city-loc-46) 13)
  ; 1634,1797 -> 1726,1673
  (road city-loc-47 city-loc-1)
  (= (road-length city-loc-47 city-loc-1) 16)
  ; 1726,1673 -> 1634,1797
  (road city-loc-1 city-loc-47)
  (= (road-length city-loc-1 city-loc-47) 16)
  ; 84,1562 -> 59,1756
  (road city-loc-49 city-loc-28)
  (= (road-length city-loc-49 city-loc-28) 20)
  ; 59,1756 -> 84,1562
  (road city-loc-28 city-loc-49)
  (= (road-length city-loc-28 city-loc-49) 20)
  ; 159,182 -> 146,11
  (road city-loc-50 city-loc-32)
  (= (road-length city-loc-50 city-loc-32) 18)
  ; 146,11 -> 159,182
  (road city-loc-32 city-loc-50)
  (= (road-length city-loc-32 city-loc-50) 18)
  ; 413,2107 -> 473,1911
  (road city-loc-51 city-loc-20)
  (= (road-length city-loc-51 city-loc-20) 21)
  ; 473,1911 -> 413,2107
  (road city-loc-20 city-loc-51)
  (= (road-length city-loc-20 city-loc-51) 21)
  ; 413,2107 -> 535,2118
  (road city-loc-51 city-loc-21)
  (= (road-length city-loc-51 city-loc-21) 13)
  ; 535,2118 -> 413,2107
  (road city-loc-21 city-loc-51)
  (= (road-length city-loc-21 city-loc-51) 13)
  ; 222,1231 -> 89,1135
  (road city-loc-53 city-loc-42)
  (= (road-length city-loc-53 city-loc-42) 17)
  ; 89,1135 -> 222,1231
  (road city-loc-42 city-loc-53)
  (= (road-length city-loc-42 city-loc-53) 17)
  ; 30,1950 -> 59,1756
  (road city-loc-54 city-loc-28)
  (= (road-length city-loc-54 city-loc-28) 20)
  ; 59,1756 -> 30,1950
  (road city-loc-28 city-loc-54)
  (= (road-length city-loc-28 city-loc-54) 20)
  ; 30,1950 -> 146,2091
  (road city-loc-54 city-loc-48)
  (= (road-length city-loc-54 city-loc-48) 19)
  ; 146,2091 -> 30,1950
  (road city-loc-48 city-loc-54)
  (= (road-length city-loc-48 city-loc-54) 19)
  ; 940,1411 -> 856,1502
  (road city-loc-56 city-loc-5)
  (= (road-length city-loc-56 city-loc-5) 13)
  ; 856,1502 -> 940,1411
  (road city-loc-5 city-loc-56)
  (= (road-length city-loc-5 city-loc-56) 13)
  ; 940,1411 -> 956,1510
  (road city-loc-56 city-loc-10)
  (= (road-length city-loc-56 city-loc-10) 10)
  ; 956,1510 -> 940,1411
  (road city-loc-10 city-loc-56)
  (= (road-length city-loc-10 city-loc-56) 10)
  ; 940,1411 -> 1070,1318
  (road city-loc-56 city-loc-43)
  (= (road-length city-loc-56 city-loc-43) 16)
  ; 1070,1318 -> 940,1411
  (road city-loc-43 city-loc-56)
  (= (road-length city-loc-43 city-loc-56) 16)
  ; 1292,2052 -> 1167,1930
  (road city-loc-57 city-loc-14)
  (= (road-length city-loc-57 city-loc-14) 18)
  ; 1167,1930 -> 1292,2052
  (road city-loc-14 city-loc-57)
  (= (road-length city-loc-14 city-loc-57) 18)
  ; 1170,737 -> 1058,778
  (road city-loc-58 city-loc-45)
  (= (road-length city-loc-58 city-loc-45) 12)
  ; 1058,778 -> 1170,737
  (road city-loc-45 city-loc-58)
  (= (road-length city-loc-45 city-loc-58) 12)
  ; 1894,150 -> 1816,1
  (road city-loc-59 city-loc-39)
  (= (road-length city-loc-59 city-loc-39) 17)
  ; 1816,1 -> 1894,150
  (road city-loc-39 city-loc-59)
  (= (road-length city-loc-39 city-loc-59) 17)
  ; 166,1472 -> 84,1562
  (road city-loc-60 city-loc-49)
  (= (road-length city-loc-60 city-loc-49) 13)
  ; 84,1562 -> 166,1472
  (road city-loc-49 city-loc-60)
  (= (road-length city-loc-49 city-loc-60) 13)
  ; 462,968 -> 400,789
  (road city-loc-62 city-loc-6)
  (= (road-length city-loc-62 city-loc-6) 19)
  ; 400,789 -> 462,968
  (road city-loc-6 city-loc-62)
  (= (road-length city-loc-6 city-loc-62) 19)
  ; 404,1473 -> 423,1679
  (road city-loc-63 city-loc-33)
  (= (road-length city-loc-63 city-loc-33) 21)
  ; 423,1679 -> 404,1473
  (road city-loc-33 city-loc-63)
  (= (road-length city-loc-33 city-loc-63) 21)
  ; 404,1473 -> 357,1588
  (road city-loc-63 city-loc-38)
  (= (road-length city-loc-63 city-loc-38) 13)
  ; 357,1588 -> 404,1473
  (road city-loc-38 city-loc-63)
  (= (road-length city-loc-38 city-loc-63) 13)
  ; 2226,19 -> 2188,177
  (road city-loc-65 city-loc-19)
  (= (road-length city-loc-65 city-loc-19) 17)
  ; 2188,177 -> 2226,19
  (road city-loc-19 city-loc-65)
  (= (road-length city-loc-19 city-loc-65) 17)
  ; 229,704 -> 400,789
  (road city-loc-66 city-loc-6)
  (= (road-length city-loc-66 city-loc-6) 20)
  ; 400,789 -> 229,704
  (road city-loc-6 city-loc-66)
  (= (road-length city-loc-6 city-loc-66) 20)
  ; 229,704 -> 337,587
  (road city-loc-66 city-loc-52)
  (= (road-length city-loc-66 city-loc-52) 16)
  ; 337,587 -> 229,704
  (road city-loc-52 city-loc-66)
  (= (road-length city-loc-52 city-loc-66) 16)
  ; 1985,908 -> 1940,1025
  (road city-loc-67 city-loc-7)
  (= (road-length city-loc-67 city-loc-7) 13)
  ; 1940,1025 -> 1985,908
  (road city-loc-7 city-loc-67)
  (= (road-length city-loc-7 city-loc-67) 13)
  ; 1260,812 -> 1058,778
  (road city-loc-68 city-loc-45)
  (= (road-length city-loc-68 city-loc-45) 21)
  ; 1058,778 -> 1260,812
  (road city-loc-45 city-loc-68)
  (= (road-length city-loc-45 city-loc-68) 21)
  ; 1260,812 -> 1170,737
  (road city-loc-68 city-loc-58)
  (= (road-length city-loc-68 city-loc-58) 12)
  ; 1170,737 -> 1260,812
  (road city-loc-58 city-loc-68)
  (= (road-length city-loc-58 city-loc-68) 12)
  ; 223,1561 -> 357,1588
  (road city-loc-69 city-loc-38)
  (= (road-length city-loc-69 city-loc-38) 14)
  ; 357,1588 -> 223,1561
  (road city-loc-38 city-loc-69)
  (= (road-length city-loc-38 city-loc-69) 14)
  ; 223,1561 -> 84,1562
  (road city-loc-69 city-loc-49)
  (= (road-length city-loc-69 city-loc-49) 14)
  ; 84,1562 -> 223,1561
  (road city-loc-49 city-loc-69)
  (= (road-length city-loc-49 city-loc-69) 14)
  ; 223,1561 -> 166,1472
  (road city-loc-69 city-loc-60)
  (= (road-length city-loc-69 city-loc-60) 11)
  ; 166,1472 -> 223,1561
  (road city-loc-60 city-loc-69)
  (= (road-length city-loc-60 city-loc-69) 11)
  ; 223,1561 -> 404,1473
  (road city-loc-69 city-loc-63)
  (= (road-length city-loc-69 city-loc-63) 21)
  ; 404,1473 -> 223,1561
  (road city-loc-63 city-loc-69)
  (= (road-length city-loc-63 city-loc-69) 21)
  ; 2030,137 -> 2188,177
  (road city-loc-71 city-loc-19)
  (= (road-length city-loc-71 city-loc-19) 17)
  ; 2188,177 -> 2030,137
  (road city-loc-19 city-loc-71)
  (= (road-length city-loc-19 city-loc-71) 17)
  ; 2030,137 -> 1894,150
  (road city-loc-71 city-loc-59)
  (= (road-length city-loc-71 city-loc-59) 14)
  ; 1894,150 -> 2030,137
  (road city-loc-59 city-loc-71)
  (= (road-length city-loc-59 city-loc-71) 14)
  ; 1779,642 -> 1959,589
  (road city-loc-72 city-loc-18)
  (= (road-length city-loc-72 city-loc-18) 19)
  ; 1959,589 -> 1779,642
  (road city-loc-18 city-loc-72)
  (= (road-length city-loc-18 city-loc-72) 19)
  ; 1971,1555 -> 1826,1556
  (road city-loc-73 city-loc-3)
  (= (road-length city-loc-73 city-loc-3) 15)
  ; 1826,1556 -> 1971,1555
  (road city-loc-3 city-loc-73)
  (= (road-length city-loc-3 city-loc-73) 15)
  ; 1971,1555 -> 1987,1683
  (road city-loc-73 city-loc-12)
  (= (road-length city-loc-73 city-loc-12) 13)
  ; 1987,1683 -> 1971,1555
  (road city-loc-12 city-loc-73)
  (= (road-length city-loc-12 city-loc-73) 13)
  ; 204,473 -> 25,446
  (road city-loc-74 city-loc-15)
  (= (road-length city-loc-74 city-loc-15) 19)
  ; 25,446 -> 204,473
  (road city-loc-15 city-loc-74)
  (= (road-length city-loc-15 city-loc-74) 19)
  ; 204,473 -> 337,587
  (road city-loc-74 city-loc-52)
  (= (road-length city-loc-74 city-loc-52) 18)
  ; 337,587 -> 204,473
  (road city-loc-52 city-loc-74)
  (= (road-length city-loc-52 city-loc-74) 18)
  ; 243,97 -> 146,11
  (road city-loc-75 city-loc-32)
  (= (road-length city-loc-75 city-loc-32) 13)
  ; 146,11 -> 243,97
  (road city-loc-32 city-loc-75)
  (= (road-length city-loc-32 city-loc-75) 13)
  ; 243,97 -> 159,182
  (road city-loc-75 city-loc-50)
  (= (road-length city-loc-75 city-loc-50) 12)
  ; 159,182 -> 243,97
  (road city-loc-50 city-loc-75)
  (= (road-length city-loc-50 city-loc-75) 12)
  ; 952,1775 -> 759,1793
  (road city-loc-76 city-loc-30)
  (= (road-length city-loc-76 city-loc-30) 20)
  ; 759,1793 -> 952,1775
  (road city-loc-30 city-loc-76)
  (= (road-length city-loc-30 city-loc-76) 20)
  ; 1226,1189 -> 1196,1341
  (road city-loc-77 city-loc-11)
  (= (road-length city-loc-77 city-loc-11) 16)
  ; 1196,1341 -> 1226,1189
  (road city-loc-11 city-loc-77)
  (= (road-length city-loc-11 city-loc-77) 16)
  ; 1226,1189 -> 1070,1318
  (road city-loc-77 city-loc-43)
  (= (road-length city-loc-77 city-loc-43) 21)
  ; 1070,1318 -> 1226,1189
  (road city-loc-43 city-loc-77)
  (= (road-length city-loc-43 city-loc-77) 21)
  ; 1334,355 -> 1248,445
  (road city-loc-78 city-loc-13)
  (= (road-length city-loc-78 city-loc-13) 13)
  ; 1248,445 -> 1334,355
  (road city-loc-13 city-loc-78)
  (= (road-length city-loc-13 city-loc-78) 13)
  ; 889,1909 -> 810,2073
  (road city-loc-79 city-loc-22)
  (= (road-length city-loc-79 city-loc-22) 19)
  ; 810,2073 -> 889,1909
  (road city-loc-22 city-loc-79)
  (= (road-length city-loc-22 city-loc-79) 19)
  ; 889,1909 -> 759,1793
  (road city-loc-79 city-loc-30)
  (= (road-length city-loc-79 city-loc-30) 18)
  ; 759,1793 -> 889,1909
  (road city-loc-30 city-loc-79)
  (= (road-length city-loc-30 city-loc-79) 18)
  ; 889,1909 -> 952,1775
  (road city-loc-79 city-loc-76)
  (= (road-length city-loc-79 city-loc-76) 15)
  ; 952,1775 -> 889,1909
  (road city-loc-76 city-loc-79)
  (= (road-length city-loc-76 city-loc-79) 15)
  ; 2117,1853 -> 2030,1991
  (road city-loc-80 city-loc-41)
  (= (road-length city-loc-80 city-loc-41) 17)
  ; 2030,1991 -> 2117,1853
  (road city-loc-41 city-loc-80)
  (= (road-length city-loc-41 city-loc-80) 17)
  ; 2175,536 -> 2067,466
  (road city-loc-81 city-loc-36)
  (= (road-length city-loc-81 city-loc-36) 13)
  ; 2067,466 -> 2175,536
  (road city-loc-36 city-loc-81)
  (= (road-length city-loc-36 city-loc-81) 13)
  ; 2075,1578 -> 1987,1683
  (road city-loc-82 city-loc-12)
  (= (road-length city-loc-82 city-loc-12) 14)
  ; 1987,1683 -> 2075,1578
  (road city-loc-12 city-loc-82)
  (= (road-length city-loc-12 city-loc-82) 14)
  ; 2075,1578 -> 1971,1555
  (road city-loc-82 city-loc-73)
  (= (road-length city-loc-82 city-loc-73) 11)
  ; 1971,1555 -> 2075,1578
  (road city-loc-73 city-loc-82)
  (= (road-length city-loc-73 city-loc-82) 11)
  ; 1155,1540 -> 956,1510
  (road city-loc-85 city-loc-10)
  (= (road-length city-loc-85 city-loc-10) 21)
  ; 956,1510 -> 1155,1540
  (road city-loc-10 city-loc-85)
  (= (road-length city-loc-10 city-loc-85) 21)
  ; 1155,1540 -> 1196,1341
  (road city-loc-85 city-loc-11)
  (= (road-length city-loc-85 city-loc-11) 21)
  ; 1196,1341 -> 1155,1540
  (road city-loc-11 city-loc-85)
  (= (road-length city-loc-11 city-loc-85) 21)
  ; 1155,1540 -> 1302,1441
  (road city-loc-85 city-loc-23)
  (= (road-length city-loc-85 city-loc-23) 18)
  ; 1302,1441 -> 1155,1540
  (road city-loc-23 city-loc-85)
  (= (road-length city-loc-23 city-loc-85) 18)
  ; 370,1951 -> 473,1911
  (road city-loc-87 city-loc-20)
  (= (road-length city-loc-87 city-loc-20) 11)
  ; 473,1911 -> 370,1951
  (road city-loc-20 city-loc-87)
  (= (road-length city-loc-20 city-loc-87) 11)
  ; 370,1951 -> 358,1834
  (road city-loc-87 city-loc-34)
  (= (road-length city-loc-87 city-loc-34) 12)
  ; 358,1834 -> 370,1951
  (road city-loc-34 city-loc-87)
  (= (road-length city-loc-34 city-loc-87) 12)
  ; 370,1951 -> 413,2107
  (road city-loc-87 city-loc-51)
  (= (road-length city-loc-87 city-loc-51) 17)
  ; 413,2107 -> 370,1951
  (road city-loc-51 city-loc-87)
  (= (road-length city-loc-51 city-loc-87) 17)
  ; 2051,1414 -> 1971,1555
  (road city-loc-88 city-loc-73)
  (= (road-length city-loc-88 city-loc-73) 17)
  ; 1971,1555 -> 2051,1414
  (road city-loc-73 city-loc-88)
  (= (road-length city-loc-73 city-loc-88) 17)
  ; 2051,1414 -> 2075,1578
  (road city-loc-88 city-loc-82)
  (= (road-length city-loc-88 city-loc-82) 17)
  ; 2075,1578 -> 2051,1414
  (road city-loc-82 city-loc-88)
  (= (road-length city-loc-82 city-loc-88) 17)
  ; 982,380 -> 959,208
  (road city-loc-90 city-loc-2)
  (= (road-length city-loc-90 city-loc-2) 18)
  ; 959,208 -> 982,380
  (road city-loc-2 city-loc-90)
  (= (road-length city-loc-2 city-loc-90) 18)
  ; 1453,1554 -> 1302,1441
  (road city-loc-91 city-loc-23)
  (= (road-length city-loc-91 city-loc-23) 19)
  ; 1302,1441 -> 1453,1554
  (road city-loc-23 city-loc-91)
  (= (road-length city-loc-23 city-loc-91) 19)
  ; 1453,1554 -> 1627,1554
  (road city-loc-91 city-loc-25)
  (= (road-length city-loc-91 city-loc-25) 18)
  ; 1627,1554 -> 1453,1554
  (road city-loc-25 city-loc-91)
  (= (road-length city-loc-25 city-loc-91) 18)
  ; 1453,1554 -> 1452,1378
  (road city-loc-91 city-loc-44)
  (= (road-length city-loc-91 city-loc-44) 18)
  ; 1452,1378 -> 1453,1554
  (road city-loc-44 city-loc-91)
  (= (road-length city-loc-44 city-loc-91) 18)
  ; 1307,1073 -> 1226,1189
  (road city-loc-92 city-loc-77)
  (= (road-length city-loc-92 city-loc-77) 15)
  ; 1226,1189 -> 1307,1073
  (road city-loc-77 city-loc-92)
  (= (road-length city-loc-77 city-loc-92) 15)
  ; 1069,508 -> 1248,445
  (road city-loc-93 city-loc-13)
  (= (road-length city-loc-93 city-loc-13) 19)
  ; 1248,445 -> 1069,508
  (road city-loc-13 city-loc-93)
  (= (road-length city-loc-13 city-loc-93) 19)
  ; 1069,508 -> 982,380
  (road city-loc-93 city-loc-90)
  (= (road-length city-loc-93 city-loc-90) 16)
  ; 982,380 -> 1069,508
  (road city-loc-90 city-loc-93)
  (= (road-length city-loc-90 city-loc-93) 16)
  ; 1850,1383 -> 1826,1556
  (road city-loc-95 city-loc-3)
  (= (road-length city-loc-95 city-loc-3) 18)
  ; 1826,1556 -> 1850,1383
  (road city-loc-3 city-loc-95)
  (= (road-length city-loc-3 city-loc-95) 18)
  ; 1850,1383 -> 2051,1414
  (road city-loc-95 city-loc-88)
  (= (road-length city-loc-95 city-loc-88) 21)
  ; 2051,1414 -> 1850,1383
  (road city-loc-88 city-loc-95)
  (= (road-length city-loc-88 city-loc-95) 21)
  ; 2138,1230 -> 2051,1414
  (road city-loc-96 city-loc-88)
  (= (road-length city-loc-96 city-loc-88) 21)
  ; 2051,1414 -> 2138,1230
  (road city-loc-88 city-loc-96)
  (= (road-length city-loc-88 city-loc-96) 21)
  ; 758,1119 -> 715,990
  (road city-loc-97 city-loc-61)
  (= (road-length city-loc-97 city-loc-61) 14)
  ; 715,990 -> 758,1119
  (road city-loc-61 city-loc-97)
  (= (road-length city-loc-61 city-loc-97) 14)
  ; 758,1119 -> 632,1256
  (road city-loc-97 city-loc-94)
  (= (road-length city-loc-97 city-loc-94) 19)
  ; 632,1256 -> 758,1119
  (road city-loc-94 city-loc-97)
  (= (road-length city-loc-94 city-loc-97) 19)
  ; 1594,774 -> 1497,619
  (road city-loc-98 city-loc-9)
  (= (road-length city-loc-98 city-loc-9) 19)
  ; 1497,619 -> 1594,774
  (road city-loc-9 city-loc-98)
  (= (road-length city-loc-9 city-loc-98) 19)
  ; 1594,774 -> 1756,877
  (road city-loc-98 city-loc-26)
  (= (road-length city-loc-98 city-loc-26) 20)
  ; 1756,877 -> 1594,774
  (road city-loc-26 city-loc-98)
  (= (road-length city-loc-26 city-loc-98) 20)
  ; 1642,2153 -> 1538,2123
  (road city-loc-99 city-loc-24)
  (= (road-length city-loc-99 city-loc-24) 11)
  ; 1538,2123 -> 1642,2153
  (road city-loc-24 city-loc-99)
  (= (road-length city-loc-24 city-loc-99) 11)
  ; 239,1400 -> 222,1231
  (road city-loc-100 city-loc-53)
  (= (road-length city-loc-100 city-loc-53) 17)
  ; 222,1231 -> 239,1400
  (road city-loc-53 city-loc-100)
  (= (road-length city-loc-53 city-loc-100) 17)
  ; 239,1400 -> 166,1472
  (road city-loc-100 city-loc-60)
  (= (road-length city-loc-100 city-loc-60) 11)
  ; 166,1472 -> 239,1400
  (road city-loc-60 city-loc-100)
  (= (road-length city-loc-60 city-loc-100) 11)
  ; 239,1400 -> 404,1473
  (road city-loc-100 city-loc-63)
  (= (road-length city-loc-100 city-loc-63) 18)
  ; 404,1473 -> 239,1400
  (road city-loc-63 city-loc-100)
  (= (road-length city-loc-63 city-loc-100) 18)
  ; 239,1400 -> 223,1561
  (road city-loc-100 city-loc-69)
  (= (road-length city-loc-100 city-loc-69) 17)
  ; 223,1561 -> 239,1400
  (road city-loc-69 city-loc-100)
  (= (road-length city-loc-69 city-loc-100) 17)
  ; 1157,1655 -> 1155,1540
  (road city-loc-101 city-loc-85)
  (= (road-length city-loc-101 city-loc-85) 12)
  ; 1155,1540 -> 1157,1655
  (road city-loc-85 city-loc-101)
  (= (road-length city-loc-85 city-loc-101) 12)
  ; 1658,1419 -> 1627,1554
  (road city-loc-102 city-loc-25)
  (= (road-length city-loc-102 city-loc-25) 14)
  ; 1627,1554 -> 1658,1419
  (road city-loc-25 city-loc-102)
  (= (road-length city-loc-25 city-loc-102) 14)
  ; 1658,1419 -> 1669,1272
  (road city-loc-102 city-loc-89)
  (= (road-length city-loc-102 city-loc-89) 15)
  ; 1669,1272 -> 1658,1419
  (road city-loc-89 city-loc-102)
  (= (road-length city-loc-89 city-loc-102) 15)
  ; 1658,1419 -> 1850,1383
  (road city-loc-102 city-loc-95)
  (= (road-length city-loc-102 city-loc-95) 20)
  ; 1850,1383 -> 1658,1419
  (road city-loc-95 city-loc-102)
  (= (road-length city-loc-95 city-loc-102) 20)
  ; 844,217 -> 959,208
  (road city-loc-103 city-loc-2)
  (= (road-length city-loc-103 city-loc-2) 12)
  ; 959,208 -> 844,217
  (road city-loc-2 city-loc-103)
  (= (road-length city-loc-2 city-loc-103) 12)
  ; 844,217 -> 688,105
  (road city-loc-103 city-loc-40)
  (= (road-length city-loc-103 city-loc-40) 20)
  ; 688,105 -> 844,217
  (road city-loc-40 city-loc-103)
  (= (road-length city-loc-40 city-loc-103) 20)
  ; 518,384 -> 419,248
  (road city-loc-104 city-loc-64)
  (= (road-length city-loc-104 city-loc-64) 17)
  ; 419,248 -> 518,384
  (road city-loc-64 city-loc-104)
  (= (road-length city-loc-64 city-loc-104) 17)
  ; 969,2028 -> 1017,2127
  (road city-loc-105 city-loc-16)
  (= (road-length city-loc-105 city-loc-16) 11)
  ; 1017,2127 -> 969,2028
  (road city-loc-16 city-loc-105)
  (= (road-length city-loc-16 city-loc-105) 11)
  ; 969,2028 -> 810,2073
  (road city-loc-105 city-loc-22)
  (= (road-length city-loc-105 city-loc-22) 17)
  ; 810,2073 -> 969,2028
  (road city-loc-22 city-loc-105)
  (= (road-length city-loc-22 city-loc-105) 17)
  ; 969,2028 -> 889,1909
  (road city-loc-105 city-loc-79)
  (= (road-length city-loc-105 city-loc-79) 15)
  ; 889,1909 -> 969,2028
  (road city-loc-79 city-loc-105)
  (= (road-length city-loc-79 city-loc-105) 15)
  ; 1446,1152 -> 1307,1073
  (road city-loc-106 city-loc-92)
  (= (road-length city-loc-106 city-loc-92) 16)
  ; 1307,1073 -> 1446,1152
  (road city-loc-92 city-loc-106)
  (= (road-length city-loc-92 city-loc-106) 16)
  ; 1750,2248 -> 1642,2153
  (road city-loc-107 city-loc-99)
  (= (road-length city-loc-107 city-loc-99) 15)
  ; 1642,2153 -> 1750,2248
  (road city-loc-99 city-loc-107)
  (= (road-length city-loc-99 city-loc-107) 15)
  ; 1776,2084 -> 1642,2153
  (road city-loc-108 city-loc-99)
  (= (road-length city-loc-108 city-loc-99) 16)
  ; 1642,2153 -> 1776,2084
  (road city-loc-99 city-loc-108)
  (= (road-length city-loc-99 city-loc-108) 16)
  ; 1776,2084 -> 1750,2248
  (road city-loc-108 city-loc-107)
  (= (road-length city-loc-108 city-loc-107) 17)
  ; 1750,2248 -> 1776,2084
  (road city-loc-107 city-loc-108)
  (= (road-length city-loc-107 city-loc-108) 17)
  ; 2212,2226 -> 2140,2074
  (road city-loc-109 city-loc-17)
  (= (road-length city-loc-109 city-loc-17) 17)
  ; 2140,2074 -> 2212,2226
  (road city-loc-17 city-loc-109)
  (= (road-length city-loc-17 city-loc-109) 17)
  ; 656,480 -> 768,574
  (road city-loc-110 city-loc-70)
  (= (road-length city-loc-110 city-loc-70) 15)
  ; 768,574 -> 656,480
  (road city-loc-70 city-loc-110)
  (= (road-length city-loc-70 city-loc-110) 15)
  ; 656,480 -> 518,384
  (road city-loc-110 city-loc-104)
  (= (road-length city-loc-110 city-loc-104) 17)
  ; 518,384 -> 656,480
  (road city-loc-104 city-loc-110)
  (= (road-length city-loc-104 city-loc-110) 17)
  ; 790,1394 -> 856,1502
  (road city-loc-111 city-loc-5)
  (= (road-length city-loc-111 city-loc-5) 13)
  ; 856,1502 -> 790,1394
  (road city-loc-5 city-loc-111)
  (= (road-length city-loc-5 city-loc-111) 13)
  ; 790,1394 -> 712,1517
  (road city-loc-111 city-loc-8)
  (= (road-length city-loc-111 city-loc-8) 15)
  ; 712,1517 -> 790,1394
  (road city-loc-8 city-loc-111)
  (= (road-length city-loc-8 city-loc-111) 15)
  ; 790,1394 -> 956,1510
  (road city-loc-111 city-loc-10)
  (= (road-length city-loc-111 city-loc-10) 21)
  ; 956,1510 -> 790,1394
  (road city-loc-10 city-loc-111)
  (= (road-length city-loc-10 city-loc-111) 21)
  ; 790,1394 -> 940,1411
  (road city-loc-111 city-loc-56)
  (= (road-length city-loc-111 city-loc-56) 16)
  ; 940,1411 -> 790,1394
  (road city-loc-56 city-loc-111)
  (= (road-length city-loc-56 city-loc-111) 16)
  ; 2220,1041 -> 2245,875
  (road city-loc-112 city-loc-37)
  (= (road-length city-loc-112 city-loc-37) 17)
  ; 2245,875 -> 2220,1041
  (road city-loc-37 city-loc-112)
  (= (road-length city-loc-37 city-loc-112) 17)
  ; 2220,1041 -> 2138,1230
  (road city-loc-112 city-loc-96)
  (= (road-length city-loc-112 city-loc-96) 21)
  ; 2138,1230 -> 2220,1041
  (road city-loc-96 city-loc-112)
  (= (road-length city-loc-96 city-loc-112) 21)
  ; 572,948 -> 715,990
  (road city-loc-113 city-loc-61)
  (= (road-length city-loc-113 city-loc-61) 15)
  ; 715,990 -> 572,948
  (road city-loc-61 city-loc-113)
  (= (road-length city-loc-61 city-loc-113) 15)
  ; 572,948 -> 462,968
  (road city-loc-113 city-loc-62)
  (= (road-length city-loc-113 city-loc-62) 12)
  ; 462,968 -> 572,948
  (road city-loc-62 city-loc-113)
  (= (road-length city-loc-62 city-loc-113) 12)
  ; 1503,1652 -> 1627,1554
  (road city-loc-114 city-loc-25)
  (= (road-length city-loc-114 city-loc-25) 16)
  ; 1627,1554 -> 1503,1652
  (road city-loc-25 city-loc-114)
  (= (road-length city-loc-25 city-loc-114) 16)
  ; 1503,1652 -> 1634,1797
  (road city-loc-114 city-loc-47)
  (= (road-length city-loc-114 city-loc-47) 20)
  ; 1634,1797 -> 1503,1652
  (road city-loc-47 city-loc-114)
  (= (road-length city-loc-47 city-loc-114) 20)
  ; 1503,1652 -> 1453,1554
  (road city-loc-114 city-loc-91)
  (= (road-length city-loc-114 city-loc-91) 11)
  ; 1453,1554 -> 1503,1652
  (road city-loc-91 city-loc-114)
  (= (road-length city-loc-91 city-loc-114) 11)
  ; 1479,1792 -> 1634,1797
  (road city-loc-115 city-loc-47)
  (= (road-length city-loc-115 city-loc-47) 16)
  ; 1634,1797 -> 1479,1792
  (road city-loc-47 city-loc-115)
  (= (road-length city-loc-47 city-loc-115) 16)
  ; 1479,1792 -> 1503,1652
  (road city-loc-115 city-loc-114)
  (= (road-length city-loc-115 city-loc-114) 15)
  ; 1503,1652 -> 1479,1792
  (road city-loc-114 city-loc-115)
  (= (road-length city-loc-114 city-loc-115) 15)
  ; 1950,810 -> 1756,877
  (road city-loc-116 city-loc-26)
  (= (road-length city-loc-116 city-loc-26) 21)
  ; 1756,877 -> 1950,810
  (road city-loc-26 city-loc-116)
  (= (road-length city-loc-26 city-loc-116) 21)
  ; 1950,810 -> 1985,908
  (road city-loc-116 city-loc-67)
  (= (road-length city-loc-116 city-loc-67) 11)
  ; 1985,908 -> 1950,810
  (road city-loc-67 city-loc-116)
  (= (road-length city-loc-67 city-loc-116) 11)
  ; 1693,1912 -> 1634,1797
  (road city-loc-117 city-loc-47)
  (= (road-length city-loc-117 city-loc-47) 13)
  ; 1634,1797 -> 1693,1912
  (road city-loc-47 city-loc-117)
  (= (road-length city-loc-47 city-loc-117) 13)
  ; 1693,1912 -> 1776,2084
  (road city-loc-117 city-loc-108)
  (= (road-length city-loc-117 city-loc-108) 20)
  ; 1776,2084 -> 1693,1912
  (road city-loc-108 city-loc-117)
  (= (road-length city-loc-108 city-loc-117) 20)
  ; 1033,1000 -> 925,838
  (road city-loc-118 city-loc-29)
  (= (road-length city-loc-118 city-loc-29) 20)
  ; 925,838 -> 1033,1000
  (road city-loc-29 city-loc-118)
  (= (road-length city-loc-29 city-loc-118) 20)
  ; 1033,1000 -> 1027,1112
  (road city-loc-118 city-loc-55)
  (= (road-length city-loc-118 city-loc-55) 12)
  ; 1027,1112 -> 1033,1000
  (road city-loc-55 city-loc-118)
  (= (road-length city-loc-55 city-loc-118) 12)
  ; 987,2236 -> 1017,2127
  (road city-loc-119 city-loc-16)
  (= (road-length city-loc-119 city-loc-16) 12)
  ; 1017,2127 -> 987,2236
  (road city-loc-16 city-loc-119)
  (= (road-length city-loc-16 city-loc-119) 12)
  ; 987,2236 -> 969,2028
  (road city-loc-119 city-loc-105)
  (= (road-length city-loc-119 city-loc-105) 21)
  ; 969,2028 -> 987,2236
  (road city-loc-105 city-loc-119)
  (= (road-length city-loc-105 city-loc-119) 21)
  ; 465,88 -> 419,248
  (road city-loc-120 city-loc-64)
  (= (road-length city-loc-120 city-loc-64) 17)
  ; 419,248 -> 465,88
  (road city-loc-64 city-loc-120)
  (= (road-length city-loc-64 city-loc-120) 17)
  ; 462,2216 -> 535,2118
  (road city-loc-121 city-loc-21)
  (= (road-length city-loc-121 city-loc-21) 13)
  ; 535,2118 -> 462,2216
  (road city-loc-21 city-loc-121)
  (= (road-length city-loc-21 city-loc-121) 13)
  ; 462,2216 -> 608,2217
  (road city-loc-121 city-loc-46)
  (= (road-length city-loc-121 city-loc-46) 15)
  ; 608,2217 -> 462,2216
  (road city-loc-46 city-loc-121)
  (= (road-length city-loc-46 city-loc-121) 15)
  ; 462,2216 -> 413,2107
  (road city-loc-121 city-loc-51)
  (= (road-length city-loc-121 city-loc-51) 12)
  ; 413,2107 -> 462,2216
  (road city-loc-51 city-loc-121)
  (= (road-length city-loc-51 city-loc-121) 12)
  ; 874,1274 -> 1070,1318
  (road city-loc-122 city-loc-43)
  (= (road-length city-loc-122 city-loc-43) 21)
  ; 1070,1318 -> 874,1274
  (road city-loc-43 city-loc-122)
  (= (road-length city-loc-43 city-loc-122) 21)
  ; 874,1274 -> 940,1411
  (road city-loc-122 city-loc-56)
  (= (road-length city-loc-122 city-loc-56) 16)
  ; 940,1411 -> 874,1274
  (road city-loc-56 city-loc-122)
  (= (road-length city-loc-56 city-loc-122) 16)
  ; 874,1274 -> 758,1119
  (road city-loc-122 city-loc-97)
  (= (road-length city-loc-122 city-loc-97) 20)
  ; 758,1119 -> 874,1274
  (road city-loc-97 city-loc-122)
  (= (road-length city-loc-97 city-loc-122) 20)
  ; 874,1274 -> 790,1394
  (road city-loc-122 city-loc-111)
  (= (road-length city-loc-122 city-loc-111) 15)
  ; 790,1394 -> 874,1274
  (road city-loc-111 city-loc-122)
  (= (road-length city-loc-111 city-loc-122) 15)
  ; 893,950 -> 925,838
  (road city-loc-123 city-loc-29)
  (= (road-length city-loc-123 city-loc-29) 12)
  ; 925,838 -> 893,950
  (road city-loc-29 city-loc-123)
  (= (road-length city-loc-29 city-loc-123) 12)
  ; 893,950 -> 715,990
  (road city-loc-123 city-loc-61)
  (= (road-length city-loc-123 city-loc-61) 19)
  ; 715,990 -> 893,950
  (road city-loc-61 city-loc-123)
  (= (road-length city-loc-61 city-loc-123) 19)
  ; 893,950 -> 1033,1000
  (road city-loc-123 city-loc-118)
  (= (road-length city-loc-123 city-loc-118) 15)
  ; 1033,1000 -> 893,950
  (road city-loc-118 city-loc-123)
  (= (road-length city-loc-118 city-loc-123) 15)
  ; 454,558 -> 337,587
  (road city-loc-124 city-loc-52)
  (= (road-length city-loc-124 city-loc-52) 13)
  ; 337,587 -> 454,558
  (road city-loc-52 city-loc-124)
  (= (road-length city-loc-52 city-loc-124) 13)
  ; 454,558 -> 518,384
  (road city-loc-124 city-loc-104)
  (= (road-length city-loc-124 city-loc-104) 19)
  ; 518,384 -> 454,558
  (road city-loc-104 city-loc-124)
  (= (road-length city-loc-104 city-loc-124) 19)
  ; 1314,1712 -> 1157,1655
  (road city-loc-125 city-loc-101)
  (= (road-length city-loc-125 city-loc-101) 17)
  ; 1157,1655 -> 1314,1712
  (road city-loc-101 city-loc-125)
  (= (road-length city-loc-101 city-loc-125) 17)
  ; 1314,1712 -> 1503,1652
  (road city-loc-125 city-loc-114)
  (= (road-length city-loc-125 city-loc-114) 20)
  ; 1503,1652 -> 1314,1712
  (road city-loc-114 city-loc-125)
  (= (road-length city-loc-114 city-loc-125) 20)
  ; 1314,1712 -> 1479,1792
  (road city-loc-125 city-loc-115)
  (= (road-length city-loc-125 city-loc-115) 19)
  ; 1479,1792 -> 1314,1712
  (road city-loc-115 city-loc-125)
  (= (road-length city-loc-115 city-loc-125) 19)
  ; 1284,2176 -> 1292,2052
  (road city-loc-126 city-loc-57)
  (= (road-length city-loc-126 city-loc-57) 13)
  ; 1292,2052 -> 1284,2176
  (road city-loc-57 city-loc-126)
  (= (road-length city-loc-57 city-loc-126) 13)
  ; 666,1853 -> 473,1911
  (road city-loc-127 city-loc-20)
  (= (road-length city-loc-127 city-loc-20) 21)
  ; 473,1911 -> 666,1853
  (road city-loc-20 city-loc-127)
  (= (road-length city-loc-20 city-loc-127) 21)
  ; 666,1853 -> 759,1793
  (road city-loc-127 city-loc-30)
  (= (road-length city-loc-127 city-loc-30) 12)
  ; 759,1793 -> 666,1853
  (road city-loc-30 city-loc-127)
  (= (road-length city-loc-30 city-loc-127) 12)
  ; 666,1853 -> 654,1747
  (road city-loc-127 city-loc-31)
  (= (road-length city-loc-127 city-loc-31) 11)
  ; 654,1747 -> 666,1853
  (road city-loc-31 city-loc-127)
  (= (road-length city-loc-31 city-loc-127) 11)
  ; 607,654 -> 768,574
  (road city-loc-128 city-loc-70)
  (= (road-length city-loc-128 city-loc-70) 18)
  ; 768,574 -> 607,654
  (road city-loc-70 city-loc-128)
  (= (road-length city-loc-70 city-loc-128) 18)
  ; 607,654 -> 656,480
  (road city-loc-128 city-loc-110)
  (= (road-length city-loc-128 city-loc-110) 19)
  ; 656,480 -> 607,654
  (road city-loc-110 city-loc-128)
  (= (road-length city-loc-110 city-loc-128) 19)
  ; 607,654 -> 454,558
  (road city-loc-128 city-loc-124)
  (= (road-length city-loc-128 city-loc-124) 19)
  ; 454,558 -> 607,654
  (road city-loc-124 city-loc-128)
  (= (road-length city-loc-124 city-loc-128) 19)
  ; 115,682 -> 229,704
  (road city-loc-129 city-loc-66)
  (= (road-length city-loc-129 city-loc-66) 12)
  ; 229,704 -> 115,682
  (road city-loc-66 city-loc-129)
  (= (road-length city-loc-66 city-loc-129) 12)
  ; 115,682 -> 13,700
  (road city-loc-129 city-loc-86)
  (= (road-length city-loc-129 city-loc-86) 11)
  ; 13,700 -> 115,682
  (road city-loc-86 city-loc-129)
  (= (road-length city-loc-86 city-loc-129) 11)
  ; 1922,2106 -> 2030,1991
  (road city-loc-130 city-loc-41)
  (= (road-length city-loc-130 city-loc-41) 16)
  ; 2030,1991 -> 1922,2106
  (road city-loc-41 city-loc-130)
  (= (road-length city-loc-41 city-loc-130) 16)
  ; 1922,2106 -> 1776,2084
  (road city-loc-130 city-loc-108)
  (= (road-length city-loc-130 city-loc-108) 15)
  ; 1776,2084 -> 1922,2106
  (road city-loc-108 city-loc-130)
  (= (road-length city-loc-108 city-loc-130) 15)
  ; 1655,128 -> 1816,1
  (road city-loc-131 city-loc-39)
  (= (road-length city-loc-131 city-loc-39) 21)
  ; 1816,1 -> 1655,128
  (road city-loc-39 city-loc-131)
  (= (road-length city-loc-39 city-loc-131) 21)
  ; 1655,128 -> 1516,58
  (road city-loc-131 city-loc-83)
  (= (road-length city-loc-131 city-loc-83) 16)
  ; 1516,58 -> 1655,128
  (road city-loc-83 city-loc-131)
  (= (road-length city-loc-83 city-loc-131) 16)
  ; 1572,1222 -> 1452,1378
  (road city-loc-132 city-loc-44)
  (= (road-length city-loc-132 city-loc-44) 20)
  ; 1452,1378 -> 1572,1222
  (road city-loc-44 city-loc-132)
  (= (road-length city-loc-44 city-loc-132) 20)
  ; 1572,1222 -> 1669,1272
  (road city-loc-132 city-loc-89)
  (= (road-length city-loc-132 city-loc-89) 11)
  ; 1669,1272 -> 1572,1222
  (road city-loc-89 city-loc-132)
  (= (road-length city-loc-89 city-loc-132) 11)
  ; 1572,1222 -> 1446,1152
  (road city-loc-132 city-loc-106)
  (= (road-length city-loc-132 city-loc-106) 15)
  ; 1446,1152 -> 1572,1222
  (road city-loc-106 city-loc-132)
  (= (road-length city-loc-106 city-loc-132) 15)
  ; 2179,1503 -> 2075,1578
  (road city-loc-133 city-loc-82)
  (= (road-length city-loc-133 city-loc-82) 13)
  ; 2075,1578 -> 2179,1503
  (road city-loc-82 city-loc-133)
  (= (road-length city-loc-82 city-loc-133) 13)
  ; 2179,1503 -> 2051,1414
  (road city-loc-133 city-loc-88)
  (= (road-length city-loc-133 city-loc-88) 16)
  ; 2051,1414 -> 2179,1503
  (road city-loc-88 city-loc-133)
  (= (road-length city-loc-88 city-loc-133) 16)
  ; 40,2129 -> 146,2091
  (road city-loc-134 city-loc-48)
  (= (road-length city-loc-134 city-loc-48) 12)
  ; 146,2091 -> 40,2129
  (road city-loc-48 city-loc-134)
  (= (road-length city-loc-48 city-loc-134) 12)
  ; 40,2129 -> 30,1950
  (road city-loc-134 city-loc-54)
  (= (road-length city-loc-134 city-loc-54) 18)
  ; 30,1950 -> 40,2129
  (road city-loc-54 city-loc-134)
  (= (road-length city-loc-54 city-loc-134) 18)
  ; 1662,949 -> 1756,877
  (road city-loc-135 city-loc-26)
  (= (road-length city-loc-135 city-loc-26) 12)
  ; 1756,877 -> 1662,949
  (road city-loc-26 city-loc-135)
  (= (road-length city-loc-26 city-loc-135) 12)
  ; 1662,949 -> 1594,774
  (road city-loc-135 city-loc-98)
  (= (road-length city-loc-135 city-loc-98) 19)
  ; 1594,774 -> 1662,949
  (road city-loc-98 city-loc-135)
  (= (road-length city-loc-98 city-loc-135) 19)
  ; 1803,1756 -> 1726,1673
  (road city-loc-136 city-loc-1)
  (= (road-length city-loc-136 city-loc-1) 12)
  ; 1726,1673 -> 1803,1756
  (road city-loc-1 city-loc-136)
  (= (road-length city-loc-1 city-loc-136) 12)
  ; 1803,1756 -> 1826,1556
  (road city-loc-136 city-loc-3)
  (= (road-length city-loc-136 city-loc-3) 21)
  ; 1826,1556 -> 1803,1756
  (road city-loc-3 city-loc-136)
  (= (road-length city-loc-3 city-loc-136) 21)
  ; 1803,1756 -> 1987,1683
  (road city-loc-136 city-loc-12)
  (= (road-length city-loc-136 city-loc-12) 20)
  ; 1987,1683 -> 1803,1756
  (road city-loc-12 city-loc-136)
  (= (road-length city-loc-12 city-loc-136) 20)
  ; 1803,1756 -> 1634,1797
  (road city-loc-136 city-loc-47)
  (= (road-length city-loc-136 city-loc-47) 18)
  ; 1634,1797 -> 1803,1756
  (road city-loc-47 city-loc-136)
  (= (road-length city-loc-47 city-loc-136) 18)
  ; 1803,1756 -> 1693,1912
  (road city-loc-136 city-loc-117)
  (= (road-length city-loc-136 city-loc-117) 20)
  ; 1693,1912 -> 1803,1756
  (road city-loc-117 city-loc-136)
  (= (road-length city-loc-117 city-loc-136) 20)
  ; 1894,461 -> 1959,589
  (road city-loc-137 city-loc-18)
  (= (road-length city-loc-137 city-loc-18) 15)
  ; 1959,589 -> 1894,461
  (road city-loc-18 city-loc-137)
  (= (road-length city-loc-18 city-loc-137) 15)
  ; 1894,461 -> 2067,466
  (road city-loc-137 city-loc-36)
  (= (road-length city-loc-137 city-loc-36) 18)
  ; 2067,466 -> 1894,461
  (road city-loc-36 city-loc-137)
  (= (road-length city-loc-36 city-loc-137) 18)
  ; 1894,461 -> 1784,346
  (road city-loc-137 city-loc-84)
  (= (road-length city-loc-137 city-loc-84) 16)
  ; 1784,346 -> 1894,461
  (road city-loc-84 city-loc-137)
  (= (road-length city-loc-84 city-loc-137) 16)
  ; 273,2035 -> 146,2091
  (road city-loc-138 city-loc-48)
  (= (road-length city-loc-138 city-loc-48) 14)
  ; 146,2091 -> 273,2035
  (road city-loc-48 city-loc-138)
  (= (road-length city-loc-48 city-loc-138) 14)
  ; 273,2035 -> 413,2107
  (road city-loc-138 city-loc-51)
  (= (road-length city-loc-138 city-loc-51) 16)
  ; 413,2107 -> 273,2035
  (road city-loc-51 city-loc-138)
  (= (road-length city-loc-51 city-loc-138) 16)
  ; 273,2035 -> 370,1951
  (road city-loc-138 city-loc-87)
  (= (road-length city-loc-138 city-loc-87) 13)
  ; 370,1951 -> 273,2035
  (road city-loc-87 city-loc-138)
  (= (road-length city-loc-87 city-loc-138) 13)
  ; 1503,730 -> 1497,619
  (road city-loc-139 city-loc-9)
  (= (road-length city-loc-139 city-loc-9) 12)
  ; 1497,619 -> 1503,730
  (road city-loc-9 city-loc-139)
  (= (road-length city-loc-9 city-loc-139) 12)
  ; 1503,730 -> 1594,774
  (road city-loc-139 city-loc-98)
  (= (road-length city-loc-139 city-loc-98) 11)
  ; 1594,774 -> 1503,730
  (road city-loc-98 city-loc-139)
  (= (road-length city-loc-98 city-loc-139) 11)
  ; 1007,1882 -> 1167,1930
  (road city-loc-140 city-loc-14)
  (= (road-length city-loc-140 city-loc-14) 17)
  ; 1167,1930 -> 1007,1882
  (road city-loc-14 city-loc-140)
  (= (road-length city-loc-14 city-loc-140) 17)
  ; 1007,1882 -> 952,1775
  (road city-loc-140 city-loc-76)
  (= (road-length city-loc-140 city-loc-76) 12)
  ; 952,1775 -> 1007,1882
  (road city-loc-76 city-loc-140)
  (= (road-length city-loc-76 city-loc-140) 12)
  ; 1007,1882 -> 889,1909
  (road city-loc-140 city-loc-79)
  (= (road-length city-loc-140 city-loc-79) 13)
  ; 889,1909 -> 1007,1882
  (road city-loc-79 city-loc-140)
  (= (road-length city-loc-79 city-loc-140) 13)
  ; 1007,1882 -> 969,2028
  (road city-loc-140 city-loc-105)
  (= (road-length city-loc-140 city-loc-105) 16)
  ; 969,2028 -> 1007,1882
  (road city-loc-105 city-loc-140)
  (= (road-length city-loc-105 city-loc-140) 16)
  ; 792,1680 -> 856,1502
  (road city-loc-141 city-loc-5)
  (= (road-length city-loc-141 city-loc-5) 19)
  ; 856,1502 -> 792,1680
  (road city-loc-5 city-loc-141)
  (= (road-length city-loc-5 city-loc-141) 19)
  ; 792,1680 -> 712,1517
  (road city-loc-141 city-loc-8)
  (= (road-length city-loc-141 city-loc-8) 19)
  ; 712,1517 -> 792,1680
  (road city-loc-8 city-loc-141)
  (= (road-length city-loc-8 city-loc-141) 19)
  ; 792,1680 -> 759,1793
  (road city-loc-141 city-loc-30)
  (= (road-length city-loc-141 city-loc-30) 12)
  ; 759,1793 -> 792,1680
  (road city-loc-30 city-loc-141)
  (= (road-length city-loc-30 city-loc-141) 12)
  ; 792,1680 -> 654,1747
  (road city-loc-141 city-loc-31)
  (= (road-length city-loc-141 city-loc-31) 16)
  ; 654,1747 -> 792,1680
  (road city-loc-31 city-loc-141)
  (= (road-length city-loc-31 city-loc-141) 16)
  ; 792,1680 -> 952,1775
  (road city-loc-141 city-loc-76)
  (= (road-length city-loc-141 city-loc-76) 19)
  ; 952,1775 -> 792,1680
  (road city-loc-76 city-loc-141)
  (= (road-length city-loc-76 city-loc-141) 19)
  ; 1698,771 -> 1756,877
  (road city-loc-142 city-loc-26)
  (= (road-length city-loc-142 city-loc-26) 13)
  ; 1756,877 -> 1698,771
  (road city-loc-26 city-loc-142)
  (= (road-length city-loc-26 city-loc-142) 13)
  ; 1698,771 -> 1779,642
  (road city-loc-142 city-loc-72)
  (= (road-length city-loc-142 city-loc-72) 16)
  ; 1779,642 -> 1698,771
  (road city-loc-72 city-loc-142)
  (= (road-length city-loc-72 city-loc-142) 16)
  ; 1698,771 -> 1594,774
  (road city-loc-142 city-loc-98)
  (= (road-length city-loc-142 city-loc-98) 11)
  ; 1594,774 -> 1698,771
  (road city-loc-98 city-loc-142)
  (= (road-length city-loc-98 city-loc-142) 11)
  ; 1698,771 -> 1662,949
  (road city-loc-142 city-loc-135)
  (= (road-length city-loc-142 city-loc-135) 19)
  ; 1662,949 -> 1698,771
  (road city-loc-135 city-loc-142)
  (= (road-length city-loc-135 city-loc-142) 19)
  ; 1698,771 -> 1503,730
  (road city-loc-142 city-loc-139)
  (= (road-length city-loc-142 city-loc-139) 20)
  ; 1503,730 -> 1698,771
  (road city-loc-139 city-loc-142)
  (= (road-length city-loc-139 city-loc-142) 20)
  ; 1689,546 -> 1516,514
  (road city-loc-143 city-loc-4)
  (= (road-length city-loc-143 city-loc-4) 18)
  ; 1516,514 -> 1689,546
  (road city-loc-4 city-loc-143)
  (= (road-length city-loc-4 city-loc-143) 18)
  ; 1689,546 -> 1497,619
  (road city-loc-143 city-loc-9)
  (= (road-length city-loc-143 city-loc-9) 21)
  ; 1497,619 -> 1689,546
  (road city-loc-9 city-loc-143)
  (= (road-length city-loc-9 city-loc-143) 21)
  ; 1689,546 -> 1779,642
  (road city-loc-143 city-loc-72)
  (= (road-length city-loc-143 city-loc-72) 14)
  ; 1779,642 -> 1689,546
  (road city-loc-72 city-loc-143)
  (= (road-length city-loc-72 city-loc-143) 14)
  ; 1462,1960 -> 1538,2123
  (road city-loc-144 city-loc-24)
  (= (road-length city-loc-144 city-loc-24) 18)
  ; 1538,2123 -> 1462,1960
  (road city-loc-24 city-loc-144)
  (= (road-length city-loc-24 city-loc-144) 18)
  ; 1462,1960 -> 1292,2052
  (road city-loc-144 city-loc-57)
  (= (road-length city-loc-144 city-loc-57) 20)
  ; 1292,2052 -> 1462,1960
  (road city-loc-57 city-loc-144)
  (= (road-length city-loc-57 city-loc-144) 20)
  ; 1462,1960 -> 1479,1792
  (road city-loc-144 city-loc-115)
  (= (road-length city-loc-144 city-loc-115) 17)
  ; 1479,1792 -> 1462,1960
  (road city-loc-115 city-loc-144)
  (= (road-length city-loc-115 city-loc-144) 17)
  ; 1958,336 -> 2067,466
  (road city-loc-145 city-loc-36)
  (= (road-length city-loc-145 city-loc-36) 17)
  ; 2067,466 -> 1958,336
  (road city-loc-36 city-loc-145)
  (= (road-length city-loc-36 city-loc-145) 17)
  ; 1958,336 -> 1894,150
  (road city-loc-145 city-loc-59)
  (= (road-length city-loc-145 city-loc-59) 20)
  ; 1894,150 -> 1958,336
  (road city-loc-59 city-loc-145)
  (= (road-length city-loc-59 city-loc-145) 20)
  ; 1958,336 -> 1784,346
  (road city-loc-145 city-loc-84)
  (= (road-length city-loc-145 city-loc-84) 18)
  ; 1784,346 -> 1958,336
  (road city-loc-84 city-loc-145)
  (= (road-length city-loc-84 city-loc-145) 18)
  ; 1958,336 -> 1894,461
  (road city-loc-145 city-loc-137)
  (= (road-length city-loc-145 city-loc-137) 14)
  ; 1894,461 -> 1958,336
  (road city-loc-137 city-loc-145)
  (= (road-length city-loc-137 city-loc-145) 14)
  ; 255,1677 -> 423,1679
  (road city-loc-146 city-loc-33)
  (= (road-length city-loc-146 city-loc-33) 17)
  ; 423,1679 -> 255,1677
  (road city-loc-33 city-loc-146)
  (= (road-length city-loc-33 city-loc-146) 17)
  ; 255,1677 -> 358,1834
  (road city-loc-146 city-loc-34)
  (= (road-length city-loc-146 city-loc-34) 19)
  ; 358,1834 -> 255,1677
  (road city-loc-34 city-loc-146)
  (= (road-length city-loc-34 city-loc-146) 19)
  ; 255,1677 -> 357,1588
  (road city-loc-146 city-loc-38)
  (= (road-length city-loc-146 city-loc-38) 14)
  ; 357,1588 -> 255,1677
  (road city-loc-38 city-loc-146)
  (= (road-length city-loc-38 city-loc-146) 14)
  ; 255,1677 -> 84,1562
  (road city-loc-146 city-loc-49)
  (= (road-length city-loc-146 city-loc-49) 21)
  ; 84,1562 -> 255,1677
  (road city-loc-49 city-loc-146)
  (= (road-length city-loc-49 city-loc-146) 21)
  ; 255,1677 -> 223,1561
  (road city-loc-146 city-loc-69)
  (= (road-length city-loc-146 city-loc-69) 12)
  ; 223,1561 -> 255,1677
  (road city-loc-69 city-loc-146)
  (= (road-length city-loc-69 city-loc-146) 12)
  ; 1401,541 -> 1516,514
  (road city-loc-147 city-loc-4)
  (= (road-length city-loc-147 city-loc-4) 12)
  ; 1516,514 -> 1401,541
  (road city-loc-4 city-loc-147)
  (= (road-length city-loc-4 city-loc-147) 12)
  ; 1401,541 -> 1497,619
  (road city-loc-147 city-loc-9)
  (= (road-length city-loc-147 city-loc-9) 13)
  ; 1497,619 -> 1401,541
  (road city-loc-9 city-loc-147)
  (= (road-length city-loc-9 city-loc-147) 13)
  ; 1401,541 -> 1248,445
  (road city-loc-147 city-loc-13)
  (= (road-length city-loc-147 city-loc-13) 19)
  ; 1248,445 -> 1401,541
  (road city-loc-13 city-loc-147)
  (= (road-length city-loc-13 city-loc-147) 19)
  ; 1401,541 -> 1334,355
  (road city-loc-147 city-loc-78)
  (= (road-length city-loc-147 city-loc-78) 20)
  ; 1334,355 -> 1401,541
  (road city-loc-78 city-loc-147)
  (= (road-length city-loc-78 city-loc-147) 20)
  ; 1917,1241 -> 1850,1383
  (road city-loc-148 city-loc-95)
  (= (road-length city-loc-148 city-loc-95) 16)
  ; 1850,1383 -> 1917,1241
  (road city-loc-95 city-loc-148)
  (= (road-length city-loc-95 city-loc-148) 16)
  ; 32,2248 -> 146,2091
  (road city-loc-149 city-loc-48)
  (= (road-length city-loc-149 city-loc-48) 20)
  ; 146,2091 -> 32,2248
  (road city-loc-48 city-loc-149)
  (= (road-length city-loc-48 city-loc-149) 20)
  ; 32,2248 -> 40,2129
  (road city-loc-149 city-loc-134)
  (= (road-length city-loc-149 city-loc-134) 12)
  ; 40,2129 -> 32,2248
  (road city-loc-134 city-loc-149)
  (= (road-length city-loc-134 city-loc-149) 12)
  ; 309,1122 -> 222,1231
  (road city-loc-150 city-loc-53)
  (= (road-length city-loc-150 city-loc-53) 14)
  ; 222,1231 -> 309,1122
  (road city-loc-53 city-loc-150)
  (= (road-length city-loc-53 city-loc-150) 14)
  ; 2064,777 -> 2245,875
  (road city-loc-151 city-loc-37)
  (= (road-length city-loc-151 city-loc-37) 21)
  ; 2245,875 -> 2064,777
  (road city-loc-37 city-loc-151)
  (= (road-length city-loc-37 city-loc-151) 21)
  ; 2064,777 -> 1985,908
  (road city-loc-151 city-loc-67)
  (= (road-length city-loc-151 city-loc-67) 16)
  ; 1985,908 -> 2064,777
  (road city-loc-67 city-loc-151)
  (= (road-length city-loc-67 city-loc-151) 16)
  ; 2064,777 -> 1950,810
  (road city-loc-151 city-loc-116)
  (= (road-length city-loc-151 city-loc-116) 12)
  ; 1950,810 -> 2064,777
  (road city-loc-116 city-loc-151)
  (= (road-length city-loc-116 city-loc-151) 12)
  ; 104,558 -> 25,446
  (road city-loc-152 city-loc-15)
  (= (road-length city-loc-152 city-loc-15) 14)
  ; 25,446 -> 104,558
  (road city-loc-15 city-loc-152)
  (= (road-length city-loc-15 city-loc-152) 14)
  ; 104,558 -> 229,704
  (road city-loc-152 city-loc-66)
  (= (road-length city-loc-152 city-loc-66) 20)
  ; 229,704 -> 104,558
  (road city-loc-66 city-loc-152)
  (= (road-length city-loc-66 city-loc-152) 20)
  ; 104,558 -> 204,473
  (road city-loc-152 city-loc-74)
  (= (road-length city-loc-152 city-loc-74) 14)
  ; 204,473 -> 104,558
  (road city-loc-74 city-loc-152)
  (= (road-length city-loc-74 city-loc-152) 14)
  ; 104,558 -> 13,700
  (road city-loc-152 city-loc-86)
  (= (road-length city-loc-152 city-loc-86) 17)
  ; 13,700 -> 104,558
  (road city-loc-86 city-loc-152)
  (= (road-length city-loc-86 city-loc-152) 17)
  ; 104,558 -> 115,682
  (road city-loc-152 city-loc-129)
  (= (road-length city-loc-152 city-loc-129) 13)
  ; 115,682 -> 104,558
  (road city-loc-129 city-loc-152)
  (= (road-length city-loc-129 city-loc-152) 13)
  ; 2021,1117 -> 1940,1025
  (road city-loc-153 city-loc-7)
  (= (road-length city-loc-153 city-loc-7) 13)
  ; 1940,1025 -> 2021,1117
  (road city-loc-7 city-loc-153)
  (= (road-length city-loc-7 city-loc-153) 13)
  ; 2021,1117 -> 2138,1230
  (road city-loc-153 city-loc-96)
  (= (road-length city-loc-153 city-loc-96) 17)
  ; 2138,1230 -> 2021,1117
  (road city-loc-96 city-loc-153)
  (= (road-length city-loc-96 city-loc-153) 17)
  ; 2021,1117 -> 1917,1241
  (road city-loc-153 city-loc-148)
  (= (road-length city-loc-153 city-loc-148) 17)
  ; 1917,1241 -> 2021,1117
  (road city-loc-148 city-loc-153)
  (= (road-length city-loc-148 city-loc-153) 17)
  ; 2216,1832 -> 2117,1853
  (road city-loc-154 city-loc-80)
  (= (road-length city-loc-154 city-loc-80) 11)
  ; 2117,1853 -> 2216,1832
  (road city-loc-80 city-loc-154)
  (= (road-length city-loc-80 city-loc-154) 11)
  ; 173,313 -> 25,446
  (road city-loc-155 city-loc-15)
  (= (road-length city-loc-155 city-loc-15) 20)
  ; 25,446 -> 173,313
  (road city-loc-15 city-loc-155)
  (= (road-length city-loc-15 city-loc-155) 20)
  ; 173,313 -> 159,182
  (road city-loc-155 city-loc-50)
  (= (road-length city-loc-155 city-loc-50) 14)
  ; 159,182 -> 173,313
  (road city-loc-50 city-loc-155)
  (= (road-length city-loc-50 city-loc-155) 14)
  ; 173,313 -> 204,473
  (road city-loc-155 city-loc-74)
  (= (road-length city-loc-155 city-loc-74) 17)
  ; 204,473 -> 173,313
  (road city-loc-74 city-loc-155)
  (= (road-length city-loc-74 city-loc-155) 17)
  ; 843,76 -> 959,208
  (road city-loc-156 city-loc-2)
  (= (road-length city-loc-156 city-loc-2) 18)
  ; 959,208 -> 843,76
  (road city-loc-2 city-loc-156)
  (= (road-length city-loc-2 city-loc-156) 18)
  ; 843,76 -> 688,105
  (road city-loc-156 city-loc-40)
  (= (road-length city-loc-156 city-loc-40) 16)
  ; 688,105 -> 843,76
  (road city-loc-40 city-loc-156)
  (= (road-length city-loc-40 city-loc-156) 16)
  ; 843,76 -> 844,217
  (road city-loc-156 city-loc-103)
  (= (road-length city-loc-156 city-loc-103) 15)
  ; 844,217 -> 843,76
  (road city-loc-103 city-loc-156)
  (= (road-length city-loc-103 city-loc-156) 15)
  ; 196,907 -> 229,704
  (road city-loc-157 city-loc-66)
  (= (road-length city-loc-157 city-loc-66) 21)
  ; 229,704 -> 196,907
  (road city-loc-66 city-loc-157)
  (= (road-length city-loc-66 city-loc-157) 21)
  ; 561,36 -> 688,105
  (road city-loc-158 city-loc-40)
  (= (road-length city-loc-158 city-loc-40) 15)
  ; 688,105 -> 561,36
  (road city-loc-40 city-loc-158)
  (= (road-length city-loc-40 city-loc-158) 15)
  ; 561,36 -> 465,88
  (road city-loc-158 city-loc-120)
  (= (road-length city-loc-158 city-loc-120) 11)
  ; 465,88 -> 561,36
  (road city-loc-120 city-loc-158)
  (= (road-length city-loc-120 city-loc-158) 11)
  ; 1096,914 -> 925,838
  (road city-loc-159 city-loc-29)
  (= (road-length city-loc-159 city-loc-29) 19)
  ; 925,838 -> 1096,914
  (road city-loc-29 city-loc-159)
  (= (road-length city-loc-29 city-loc-159) 19)
  ; 1096,914 -> 1058,778
  (road city-loc-159 city-loc-45)
  (= (road-length city-loc-159 city-loc-45) 15)
  ; 1058,778 -> 1096,914
  (road city-loc-45 city-loc-159)
  (= (road-length city-loc-45 city-loc-159) 15)
  ; 1096,914 -> 1170,737
  (road city-loc-159 city-loc-58)
  (= (road-length city-loc-159 city-loc-58) 20)
  ; 1170,737 -> 1096,914
  (road city-loc-58 city-loc-159)
  (= (road-length city-loc-58 city-loc-159) 20)
  ; 1096,914 -> 1260,812
  (road city-loc-159 city-loc-68)
  (= (road-length city-loc-159 city-loc-68) 20)
  ; 1260,812 -> 1096,914
  (road city-loc-68 city-loc-159)
  (= (road-length city-loc-68 city-loc-159) 20)
  ; 1096,914 -> 1033,1000
  (road city-loc-159 city-loc-118)
  (= (road-length city-loc-159 city-loc-118) 11)
  ; 1033,1000 -> 1096,914
  (road city-loc-118 city-loc-159)
  (= (road-length city-loc-118 city-loc-159) 11)
  ; 1096,914 -> 893,950
  (road city-loc-159 city-loc-123)
  (= (road-length city-loc-159 city-loc-123) 21)
  ; 893,950 -> 1096,914
  (road city-loc-123 city-loc-159)
  (= (road-length city-loc-123 city-loc-159) 21)
  ; 340,2184 -> 535,2118
  (road city-loc-160 city-loc-21)
  (= (road-length city-loc-160 city-loc-21) 21)
  ; 535,2118 -> 340,2184
  (road city-loc-21 city-loc-160)
  (= (road-length city-loc-21 city-loc-160) 21)
  ; 340,2184 -> 413,2107
  (road city-loc-160 city-loc-51)
  (= (road-length city-loc-160 city-loc-51) 11)
  ; 413,2107 -> 340,2184
  (road city-loc-51 city-loc-160)
  (= (road-length city-loc-51 city-loc-160) 11)
  ; 340,2184 -> 462,2216
  (road city-loc-160 city-loc-121)
  (= (road-length city-loc-160 city-loc-121) 13)
  ; 462,2216 -> 340,2184
  (road city-loc-121 city-loc-160)
  (= (road-length city-loc-121 city-loc-160) 13)
  ; 340,2184 -> 273,2035
  (road city-loc-160 city-loc-138)
  (= (road-length city-loc-160 city-loc-138) 17)
  ; 273,2035 -> 340,2184
  (road city-loc-138 city-loc-160)
  (= (road-length city-loc-138 city-loc-160) 17)
  ; 465,1086 -> 462,968
  (road city-loc-161 city-loc-62)
  (= (road-length city-loc-161 city-loc-62) 12)
  ; 462,968 -> 465,1086
  (road city-loc-62 city-loc-161)
  (= (road-length city-loc-62 city-loc-161) 12)
  ; 465,1086 -> 572,948
  (road city-loc-161 city-loc-113)
  (= (road-length city-loc-161 city-loc-113) 18)
  ; 572,948 -> 465,1086
  (road city-loc-113 city-loc-161)
  (= (road-length city-loc-113 city-loc-161) 18)
  ; 465,1086 -> 309,1122
  (road city-loc-161 city-loc-150)
  (= (road-length city-loc-161 city-loc-150) 16)
  ; 309,1122 -> 465,1086
  (road city-loc-150 city-loc-161)
  (= (road-length city-loc-150 city-loc-161) 16)
  ; 1321,1914 -> 1167,1930
  (road city-loc-162 city-loc-14)
  (= (road-length city-loc-162 city-loc-14) 16)
  ; 1167,1930 -> 1321,1914
  (road city-loc-14 city-loc-162)
  (= (road-length city-loc-14 city-loc-162) 16)
  ; 1321,1914 -> 1292,2052
  (road city-loc-162 city-loc-57)
  (= (road-length city-loc-162 city-loc-57) 15)
  ; 1292,2052 -> 1321,1914
  (road city-loc-57 city-loc-162)
  (= (road-length city-loc-57 city-loc-162) 15)
  ; 1321,1914 -> 1479,1792
  (road city-loc-162 city-loc-115)
  (= (road-length city-loc-162 city-loc-115) 20)
  ; 1479,1792 -> 1321,1914
  (road city-loc-115 city-loc-162)
  (= (road-length city-loc-115 city-loc-162) 20)
  ; 1321,1914 -> 1314,1712
  (road city-loc-162 city-loc-125)
  (= (road-length city-loc-162 city-loc-125) 21)
  ; 1314,1712 -> 1321,1914
  (road city-loc-125 city-loc-162)
  (= (road-length city-loc-125 city-loc-162) 21)
  ; 1321,1914 -> 1462,1960
  (road city-loc-162 city-loc-144)
  (= (road-length city-loc-162 city-loc-144) 15)
  ; 1462,1960 -> 1321,1914
  (road city-loc-144 city-loc-162)
  (= (road-length city-loc-144 city-loc-162) 15)
  ; 859,1144 -> 1027,1112
  (road city-loc-163 city-loc-55)
  (= (road-length city-loc-163 city-loc-55) 18)
  ; 1027,1112 -> 859,1144
  (road city-loc-55 city-loc-163)
  (= (road-length city-loc-55 city-loc-163) 18)
  ; 859,1144 -> 758,1119
  (road city-loc-163 city-loc-97)
  (= (road-length city-loc-163 city-loc-97) 11)
  ; 758,1119 -> 859,1144
  (road city-loc-97 city-loc-163)
  (= (road-length city-loc-97 city-loc-163) 11)
  ; 859,1144 -> 874,1274
  (road city-loc-163 city-loc-122)
  (= (road-length city-loc-163 city-loc-122) 14)
  ; 874,1274 -> 859,1144
  (road city-loc-122 city-loc-163)
  (= (road-length city-loc-122 city-loc-163) 14)
  ; 859,1144 -> 893,950
  (road city-loc-163 city-loc-123)
  (= (road-length city-loc-163 city-loc-123) 20)
  ; 893,950 -> 859,1144
  (road city-loc-123 city-loc-163)
  (= (road-length city-loc-123 city-loc-163) 20)
  (at package-1 city-loc-42)
  (at package-2 city-loc-63)
  (at package-3 city-loc-41)
  (at package-4 city-loc-125)
  (at package-5 city-loc-122)
  (at package-6 city-loc-144)
  (at package-7 city-loc-147)
  (at package-8 city-loc-161)
  (at package-9 city-loc-89)
  (at package-10 city-loc-85)
  (at package-11 city-loc-162)
  (at package-12 city-loc-105)
  (at package-13 city-loc-123)
  (at package-14 city-loc-95)
  (at package-15 city-loc-2)
  (at package-16 city-loc-29)
  (at package-17 city-loc-86)
  (at package-18 city-loc-141)
  (at package-19 city-loc-77)
  (at package-20 city-loc-123)
  (at package-21 city-loc-51)
  (at package-22 city-loc-109)
  (at package-23 city-loc-106)
  (at package-24 city-loc-125)
  (at package-25 city-loc-40)
  (at package-26 city-loc-129)
  (at package-27 city-loc-138)
  (at package-28 city-loc-51)
  (at package-29 city-loc-135)
  (at package-30 city-loc-118)
  (at package-31 city-loc-80)
  (at package-32 city-loc-7)
  (at package-33 city-loc-107)
  (at package-34 city-loc-13)
  (at package-35 city-loc-66)
  (at package-36 city-loc-53)
  (at package-37 city-loc-88)
  (at package-38 city-loc-148)
  (at package-39 city-loc-163)
  (at package-40 city-loc-112)
  (at package-41 city-loc-150)
  (at package-42 city-loc-145)
  (at package-43 city-loc-37)
  (at package-44 city-loc-62)
  (at package-45 city-loc-5)
  (at package-46 city-loc-122)
  (at package-47 city-loc-140)
  (at package-48 city-loc-69)
  (at package-49 city-loc-79)
  (at package-50 city-loc-146)
  (at package-51 city-loc-85)
  (at package-52 city-loc-85)
  (at package-53 city-loc-143)
  (at package-54 city-loc-140)
  (at package-55 city-loc-112)
  (at package-56 city-loc-53)
  (at package-57 city-loc-34)
  (at package-58 city-loc-162)
  (at package-59 city-loc-159)
  (at package-60 city-loc-52)
  (at package-61 city-loc-98)
  (at package-62 city-loc-107)
  (at package-63 city-loc-76)
  (at package-64 city-loc-90)
  (at package-65 city-loc-3)
  (at package-66 city-loc-105)
  (at package-67 city-loc-9)
  (at package-68 city-loc-155)
  (at package-69 city-loc-14)
  (at package-70 city-loc-76)
  (at package-71 city-loc-127)
  (at package-72 city-loc-46)
  (at package-73 city-loc-68)
  (at package-74 city-loc-90)
  (at package-75 city-loc-133)
  (at package-76 city-loc-136)
  (at package-77 city-loc-36)
  (at package-78 city-loc-19)
  (at package-79 city-loc-41)
  (at package-80 city-loc-6)
  (at package-81 city-loc-66)
  (at package-82 city-loc-29)
  (at package-83 city-loc-47)
  (at package-84 city-loc-123)
  (at package-85 city-loc-142)
  (at package-86 city-loc-97)
  (at package-87 city-loc-118)
  (at package-88 city-loc-8)
  (at package-89 city-loc-112)
  (at package-90 city-loc-54)
  (at package-91 city-loc-144)
  (at package-92 city-loc-120)
  (at package-93 city-loc-68)
  (at package-94 city-loc-40)
  (at package-95 city-loc-71)
  (at package-96 city-loc-161)
  (at package-97 city-loc-120)
  (at package-98 city-loc-100)
  (at package-99 city-loc-1)
  (at package-100 city-loc-96)
  (at package-101 city-loc-95)
  (at package-102 city-loc-55)
  (at package-103 city-loc-131)
  (at package-104 city-loc-109)
  (at package-105 city-loc-10)
  (at package-106 city-loc-145)
  (at package-107 city-loc-29)
  (at package-108 city-loc-92)
  (at package-109 city-loc-21)
  (at package-110 city-loc-154)
  (at package-111 city-loc-53)
  (at package-112 city-loc-123)
  (at package-113 city-loc-101)
  (at package-114 city-loc-112)
  (at package-115 city-loc-52)
  (at package-116 city-loc-147)
  (at package-117 city-loc-99)
  (at package-118 city-loc-28)
  (at package-119 city-loc-150)
  (at package-120 city-loc-74)
  (at package-121 city-loc-44)
  (at package-122 city-loc-39)
  (at package-123 city-loc-118)
  (at package-124 city-loc-90)
  (at package-125 city-loc-158)
  (at package-126 city-loc-97)
  (at package-127 city-loc-87)
  (at package-128 city-loc-40)
  (at package-129 city-loc-37)
  (at package-130 city-loc-26)
  (at package-131 city-loc-111)
  (at package-132 city-loc-116)
  (at package-133 city-loc-51)
  (at package-134 city-loc-14)
  (at package-135 city-loc-120)
  (at package-136 city-loc-116)
  (at package-137 city-loc-34)
  (at package-138 city-loc-79)
  (at package-139 city-loc-47)
  (at package-140 city-loc-72)
  (at package-141 city-loc-125)
  (at package-142 city-loc-123)
  (at package-143 city-loc-134)
  (at package-144 city-loc-30)
  (at package-145 city-loc-158)
  (at package-146 city-loc-65)
  (at package-147 city-loc-127)
  (at package-148 city-loc-73)
  (at package-149 city-loc-58)
  (at package-150 city-loc-65)
  (at package-151 city-loc-61)
  (at package-152 city-loc-144)
  (at package-153 city-loc-34)
  (at package-154 city-loc-31)
  (at package-155 city-loc-10)
  (at package-156 city-loc-59)
  (at package-157 city-loc-88)
  (at package-158 city-loc-83)
  (at package-159 city-loc-54)
  (at package-160 city-loc-1)
  (at package-161 city-loc-156)
  (at package-162 city-loc-125)
  (at package-163 city-loc-82)
  (at truck-1 city-loc-123)
  (capacity truck-1 capacity-4)
  (at truck-2 city-loc-16)
  (capacity truck-2 capacity-3)
  (at truck-3 city-loc-61)
  (capacity truck-3 capacity-4)
  (at truck-4 city-loc-150)
  (capacity truck-4 capacity-2)
  (at truck-5 city-loc-62)
  (capacity truck-5 capacity-4)
  (at truck-6 city-loc-19)
  (capacity truck-6 capacity-4)
  (at truck-7 city-loc-103)
  (capacity truck-7 capacity-3)
  (at truck-8 city-loc-24)
  (capacity truck-8 capacity-2)
  (at truck-9 city-loc-126)
  (capacity truck-9 capacity-4)
  (at truck-10 city-loc-114)
  (capacity truck-10 capacity-2)
 )
 (:goal (and
  (at package-1 city-loc-115)
  (at package-2 city-loc-75)
  (at package-3 city-loc-122)
  (at package-4 city-loc-127)
  (at package-5 city-loc-140)
  (at package-6 city-loc-100)
  (at package-7 city-loc-142)
  (at package-8 city-loc-118)
  (at package-9 city-loc-144)
  (at package-10 city-loc-8)
  (at package-11 city-loc-155)
  (at package-12 city-loc-98)
  (at package-13 city-loc-56)
  (at package-14 city-loc-72)
  (at package-15 city-loc-107)
  (at package-16 city-loc-125)
  (at package-17 city-loc-126)
  (at package-18 city-loc-106)
  (at package-19 city-loc-76)
  (at package-20 city-loc-118)
  (at package-21 city-loc-71)
  (at package-22 city-loc-129)
  (at package-23 city-loc-80)
  (at package-24 city-loc-155)
  (at package-25 city-loc-59)
  (at package-26 city-loc-146)
  (at package-27 city-loc-157)
  (at package-28 city-loc-130)
  (at package-29 city-loc-68)
  (at package-30 city-loc-107)
  (at package-31 city-loc-86)
  (at package-32 city-loc-160)
  (at package-33 city-loc-26)
  (at package-34 city-loc-107)
  (at package-35 city-loc-154)
  (at package-36 city-loc-50)
  (at package-37 city-loc-153)
  (at package-38 city-loc-150)
  (at package-39 city-loc-64)
  (at package-40 city-loc-70)
  (at package-41 city-loc-53)
  (at package-42 city-loc-58)
  (at package-43 city-loc-97)
  (at package-44 city-loc-11)
  (at package-45 city-loc-111)
  (at package-46 city-loc-65)
  (at package-47 city-loc-1)
  (at package-48 city-loc-106)
  (at package-49 city-loc-81)
  (at package-50 city-loc-54)
  (at package-51 city-loc-55)
  (at package-52 city-loc-86)
  (at package-53 city-loc-127)
  (at package-54 city-loc-24)
  (at package-55 city-loc-88)
  (at package-56 city-loc-14)
  (at package-57 city-loc-154)
  (at package-58 city-loc-119)
  (at package-59 city-loc-124)
  (at package-60 city-loc-31)
  (at package-61 city-loc-120)
  (at package-62 city-loc-57)
  (at package-63 city-loc-50)
  (at package-64 city-loc-122)
  (at package-65 city-loc-83)
  (at package-66 city-loc-35)
  (at package-67 city-loc-5)
  (at package-68 city-loc-91)
  (at package-69 city-loc-7)
  (at package-70 city-loc-84)
  (at package-71 city-loc-49)
  (at package-72 city-loc-162)
  (at package-73 city-loc-149)
  (at package-74 city-loc-150)
  (at package-75 city-loc-31)
  (at package-76 city-loc-89)
  (at package-77 city-loc-135)
  (at package-78 city-loc-119)
  (at package-79 city-loc-78)
  (at package-80 city-loc-13)
  (at package-81 city-loc-8)
  (at package-82 city-loc-156)
  (at package-83 city-loc-89)
  (at package-84 city-loc-105)
  (at package-85 city-loc-148)
  (at package-86 city-loc-69)
  (at package-87 city-loc-95)
  (at package-88 city-loc-69)
  (at package-89 city-loc-151)
  (at package-90 city-loc-76)
  (at package-91 city-loc-114)
  (at package-92 city-loc-57)
  (at package-93 city-loc-12)
  (at package-94 city-loc-52)
  (at package-95 city-loc-131)
  (at package-96 city-loc-79)
  (at package-97 city-loc-46)
  (at package-98 city-loc-32)
  (at package-99 city-loc-111)
  (at package-100 city-loc-138)
  (at package-101 city-loc-96)
  (at package-102 city-loc-134)
  (at package-103 city-loc-83)
  (at package-104 city-loc-58)
  (at package-105 city-loc-14)
  (at package-106 city-loc-40)
  (at package-107 city-loc-60)
  (at package-108 city-loc-69)
  (at package-109 city-loc-124)
  (at package-110 city-loc-131)
  (at package-111 city-loc-107)
  (at package-112 city-loc-69)
  (at package-113 city-loc-55)
  (at package-114 city-loc-44)
  (at package-115 city-loc-21)
  (at package-116 city-loc-15)
  (at package-117 city-loc-154)
  (at package-118 city-loc-18)
  (at package-119 city-loc-85)
  (at package-120 city-loc-18)
  (at package-121 city-loc-40)
  (at package-122 city-loc-38)
  (at package-123 city-loc-133)
  (at package-124 city-loc-17)
  (at package-125 city-loc-74)
  (at package-126 city-loc-160)
  (at package-127 city-loc-10)
  (at package-128 city-loc-72)
  (at package-129 city-loc-133)
  (at package-130 city-loc-73)
  (at package-131 city-loc-28)
  (at package-132 city-loc-8)
  (at package-133 city-loc-78)
  (at package-134 city-loc-95)
  (at package-135 city-loc-53)
  (at package-136 city-loc-147)
  (at package-137 city-loc-146)
  (at package-138 city-loc-101)
  (at package-139 city-loc-57)
  (at package-140 city-loc-105)
  (at package-141 city-loc-139)
  (at package-142 city-loc-59)
  (at package-143 city-loc-3)
  (at package-144 city-loc-64)
  (at package-145 city-loc-105)
  (at package-146 city-loc-129)
  (at package-147 city-loc-96)
  (at package-148 city-loc-58)
  (at package-149 city-loc-110)
  (at package-150 city-loc-14)
  (at package-151 city-loc-43)
  (at package-152 city-loc-67)
  (at package-153 city-loc-138)
  (at package-154 city-loc-158)
  (at package-155 city-loc-26)
  (at package-156 city-loc-107)
  (at package-157 city-loc-110)
  (at package-158 city-loc-137)
  (at package-159 city-loc-155)
  (at package-160 city-loc-42)
  (at package-161 city-loc-158)
  (at package-162 city-loc-89)
  (at package-163 city-loc-11)
 ))
 (:metric minimize (total-cost))
)
