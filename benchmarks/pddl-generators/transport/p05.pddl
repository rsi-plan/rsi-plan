; Transport city-sequential-217nodes-1000size-3degree-100mindistance-12trucks-217packages-5seed

(define (problem transport-city-sequential-217nodes-1000size-3degree-100mindistance-12trucks-217packages-5seed)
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
  city-loc-164 - location
  city-loc-165 - location
  city-loc-166 - location
  city-loc-167 - location
  city-loc-168 - location
  city-loc-169 - location
  city-loc-170 - location
  city-loc-171 - location
  city-loc-172 - location
  city-loc-173 - location
  city-loc-174 - location
  city-loc-175 - location
  city-loc-176 - location
  city-loc-177 - location
  city-loc-178 - location
  city-loc-179 - location
  city-loc-180 - location
  city-loc-181 - location
  city-loc-182 - location
  city-loc-183 - location
  city-loc-184 - location
  city-loc-185 - location
  city-loc-186 - location
  city-loc-187 - location
  city-loc-188 - location
  city-loc-189 - location
  city-loc-190 - location
  city-loc-191 - location
  city-loc-192 - location
  city-loc-193 - location
  city-loc-194 - location
  city-loc-195 - location
  city-loc-196 - location
  city-loc-197 - location
  city-loc-198 - location
  city-loc-199 - location
  city-loc-200 - location
  city-loc-201 - location
  city-loc-202 - location
  city-loc-203 - location
  city-loc-204 - location
  city-loc-205 - location
  city-loc-206 - location
  city-loc-207 - location
  city-loc-208 - location
  city-loc-209 - location
  city-loc-210 - location
  city-loc-211 - location
  city-loc-212 - location
  city-loc-213 - location
  city-loc-214 - location
  city-loc-215 - location
  city-loc-216 - location
  city-loc-217 - location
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
  truck-11 - vehicle
  truck-12 - vehicle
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
  package-164 - package
  package-165 - package
  package-166 - package
  package-167 - package
  package-168 - package
  package-169 - package
  package-170 - package
  package-171 - package
  package-172 - package
  package-173 - package
  package-174 - package
  package-175 - package
  package-176 - package
  package-177 - package
  package-178 - package
  package-179 - package
  package-180 - package
  package-181 - package
  package-182 - package
  package-183 - package
  package-184 - package
  package-185 - package
  package-186 - package
  package-187 - package
  package-188 - package
  package-189 - package
  package-190 - package
  package-191 - package
  package-192 - package
  package-193 - package
  package-194 - package
  package-195 - package
  package-196 - package
  package-197 - package
  package-198 - package
  package-199 - package
  package-200 - package
  package-201 - package
  package-202 - package
  package-203 - package
  package-204 - package
  package-205 - package
  package-206 - package
  package-207 - package
  package-208 - package
  package-209 - package
  package-210 - package
  package-211 - package
  package-212 - package
  package-213 - package
  package-214 - package
  package-215 - package
  package-216 - package
  package-217 - package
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
  ; 1332,1946 -> 1442,1934
  (road city-loc-11 city-loc-6)
  (= (road-length city-loc-11 city-loc-6) 12)
  ; 1442,1934 -> 1332,1946
  (road city-loc-6 city-loc-11)
  (= (road-length city-loc-6 city-loc-11) 12)
  ; 2141,1082 -> 2007,1115
  (road city-loc-16 city-loc-1)
  (= (road-length city-loc-16 city-loc-1) 14)
  ; 2007,1115 -> 2141,1082
  (road city-loc-1 city-loc-16)
  (= (road-length city-loc-1 city-loc-16) 14)
  ; 189,2089 -> 214,2187
  (road city-loc-17 city-loc-4)
  (= (road-length city-loc-17 city-loc-4) 11)
  ; 214,2187 -> 189,2089
  (road city-loc-4 city-loc-17)
  (= (road-length city-loc-4 city-loc-17) 11)
  ; 2133,932 -> 2141,1082
  (road city-loc-20 city-loc-16)
  (= (road-length city-loc-20 city-loc-16) 15)
  ; 2141,1082 -> 2133,932
  (road city-loc-16 city-loc-20)
  (= (road-length city-loc-16 city-loc-20) 15)
  ; 1951,1280 -> 2007,1115
  (road city-loc-22 city-loc-1)
  (= (road-length city-loc-22 city-loc-1) 18)
  ; 2007,1115 -> 1951,1280
  (road city-loc-1 city-loc-22)
  (= (road-length city-loc-1 city-loc-22) 18)
  ; 1951,1280 -> 1804,1281
  (road city-loc-22 city-loc-9)
  (= (road-length city-loc-22 city-loc-9) 15)
  ; 1804,1281 -> 1951,1280
  (road city-loc-9 city-loc-22)
  (= (road-length city-loc-9 city-loc-22) 15)
  ; 1971,2134 -> 2090,2243
  (road city-loc-25 city-loc-19)
  (= (road-length city-loc-25 city-loc-19) 17)
  ; 2090,2243 -> 1971,2134
  (road city-loc-19 city-loc-25)
  (= (road-length city-loc-19 city-loc-25) 17)
  ; 1971,2134 -> 1845,2004
  (road city-loc-25 city-loc-23)
  (= (road-length city-loc-25 city-loc-23) 19)
  ; 1845,2004 -> 1971,2134
  (road city-loc-23 city-loc-25)
  (= (road-length city-loc-23 city-loc-25) 19)
  ; 2094,1179 -> 2007,1115
  (road city-loc-26 city-loc-1)
  (= (road-length city-loc-26 city-loc-1) 11)
  ; 2007,1115 -> 2094,1179
  (road city-loc-1 city-loc-26)
  (= (road-length city-loc-1 city-loc-26) 11)
  ; 2094,1179 -> 2141,1082
  (road city-loc-26 city-loc-16)
  (= (road-length city-loc-26 city-loc-16) 11)
  ; 2141,1082 -> 2094,1179
  (road city-loc-16 city-loc-26)
  (= (road-length city-loc-16 city-loc-26) 11)
  ; 2094,1179 -> 1951,1280
  (road city-loc-26 city-loc-22)
  (= (road-length city-loc-26 city-loc-22) 18)
  ; 1951,1280 -> 2094,1179
  (road city-loc-22 city-loc-26)
  (= (road-length city-loc-22 city-loc-26) 18)
  ; 2100,426 -> 2110,311
  (road city-loc-28 city-loc-7)
  (= (road-length city-loc-28 city-loc-7) 12)
  ; 2110,311 -> 2100,426
  (road city-loc-7 city-loc-28)
  (= (road-length city-loc-7 city-loc-28) 12)
  ; 724,1878 -> 581,1773
  (road city-loc-29 city-loc-18)
  (= (road-length city-loc-29 city-loc-18) 18)
  ; 581,1773 -> 724,1878
  (road city-loc-18 city-loc-29)
  (= (road-length city-loc-18 city-loc-29) 18)
  ; 815,1834 -> 724,1878
  (road city-loc-31 city-loc-29)
  (= (road-length city-loc-31 city-loc-29) 11)
  ; 724,1878 -> 815,1834
  (road city-loc-29 city-loc-31)
  (= (road-length city-loc-29 city-loc-31) 11)
  ; 339,1702 -> 184,1692
  (road city-loc-32 city-loc-21)
  (= (road-length city-loc-32 city-loc-21) 16)
  ; 184,1692 -> 339,1702
  (road city-loc-21 city-loc-32)
  (= (road-length city-loc-21 city-loc-32) 16)
  ; 336,198 -> 475,226
  (road city-loc-33 city-loc-24)
  (= (road-length city-loc-33 city-loc-24) 15)
  ; 475,226 -> 336,198
  (road city-loc-24 city-loc-33)
  (= (road-length city-loc-24 city-loc-33) 15)
  ; 1227,1990 -> 1332,1946
  (road city-loc-34 city-loc-11)
  (= (road-length city-loc-34 city-loc-11) 12)
  ; 1332,1946 -> 1227,1990
  (road city-loc-11 city-loc-34)
  (= (road-length city-loc-11 city-loc-34) 12)
  ; 1890,2204 -> 1971,2134
  (road city-loc-35 city-loc-25)
  (= (road-length city-loc-35 city-loc-25) 11)
  ; 1971,2134 -> 1890,2204
  (road city-loc-25 city-loc-35)
  (= (road-length city-loc-25 city-loc-35) 11)
  ; 1602,500 -> 1746,551
  (road city-loc-36 city-loc-2)
  (= (road-length city-loc-36 city-loc-2) 16)
  ; 1746,551 -> 1602,500
  (road city-loc-2 city-loc-36)
  (= (road-length city-loc-2 city-loc-36) 16)
  ; 1031,1379 -> 1141,1437
  (road city-loc-42 city-loc-15)
  (= (road-length city-loc-42 city-loc-15) 13)
  ; 1141,1437 -> 1031,1379
  (road city-loc-15 city-loc-42)
  (= (road-length city-loc-15 city-loc-42) 13)
  ; 1700,292 -> 1786,193
  (road city-loc-43 city-loc-39)
  (= (road-length city-loc-43 city-loc-39) 14)
  ; 1786,193 -> 1700,292
  (road city-loc-39 city-loc-43)
  (= (road-length city-loc-39 city-loc-43) 14)
  ; 1383,1534 -> 1344,1374
  (road city-loc-47 city-loc-30)
  (= (road-length city-loc-47 city-loc-30) 17)
  ; 1344,1374 -> 1383,1534
  (road city-loc-30 city-loc-47)
  (= (road-length city-loc-30 city-loc-47) 17)
  ; 1383,1534 -> 1290,1570
  (road city-loc-47 city-loc-46)
  (= (road-length city-loc-47 city-loc-46) 10)
  ; 1290,1570 -> 1383,1534
  (road city-loc-46 city-loc-47)
  (= (road-length city-loc-46 city-loc-47) 10)
  ; 1235,785 -> 1375,892
  (road city-loc-48 city-loc-10)
  (= (road-length city-loc-48 city-loc-10) 18)
  ; 1375,892 -> 1235,785
  (road city-loc-10 city-loc-48)
  (= (road-length city-loc-10 city-loc-48) 18)
  ; 1658,1331 -> 1804,1281
  (road city-loc-50 city-loc-9)
  (= (road-length city-loc-50 city-loc-9) 16)
  ; 1804,1281 -> 1658,1331
  (road city-loc-9 city-loc-50)
  (= (road-length city-loc-9 city-loc-50) 16)
  ; 254,1943 -> 189,2089
  (road city-loc-51 city-loc-17)
  (= (road-length city-loc-51 city-loc-17) 16)
  ; 189,2089 -> 254,1943
  (road city-loc-17 city-loc-51)
  (= (road-length city-loc-17 city-loc-51) 16)
  ; 262,1534 -> 184,1692
  (road city-loc-52 city-loc-21)
  (= (road-length city-loc-52 city-loc-21) 18)
  ; 184,1692 -> 262,1534
  (road city-loc-21 city-loc-52)
  (= (road-length city-loc-21 city-loc-52) 18)
  ; 919,883 -> 913,770
  (road city-loc-53 city-loc-8)
  (= (road-length city-loc-53 city-loc-8) 12)
  ; 913,770 -> 919,883
  (road city-loc-8 city-loc-53)
  (= (road-length city-loc-8 city-loc-53) 12)
  ; 1511,999 -> 1375,892
  (road city-loc-54 city-loc-10)
  (= (road-length city-loc-54 city-loc-10) 18)
  ; 1375,892 -> 1511,999
  (road city-loc-10 city-loc-54)
  (= (road-length city-loc-10 city-loc-54) 18)
  ; 1511,999 -> 1637,912
  (road city-loc-54 city-loc-38)
  (= (road-length city-loc-54 city-loc-38) 16)
  ; 1637,912 -> 1511,999
  (road city-loc-38 city-loc-54)
  (= (road-length city-loc-38 city-loc-54) 16)
  ; 349,2201 -> 214,2187
  (road city-loc-56 city-loc-4)
  (= (road-length city-loc-56 city-loc-4) 14)
  ; 214,2187 -> 349,2201
  (road city-loc-4 city-loc-56)
  (= (road-length city-loc-4 city-loc-56) 14)
  ; 2009,910 -> 2133,932
  (road city-loc-57 city-loc-20)
  (= (road-length city-loc-57 city-loc-20) 13)
  ; 2133,932 -> 2009,910
  (road city-loc-20 city-loc-57)
  (= (road-length city-loc-20 city-loc-57) 13)
  ; 351,1916 -> 254,1943
  (road city-loc-58 city-loc-51)
  (= (road-length city-loc-58 city-loc-51) 11)
  ; 254,1943 -> 351,1916
  (road city-loc-51 city-loc-58)
  (= (road-length city-loc-51 city-loc-58) 11)
  ; 1907,906 -> 2009,910
  (road city-loc-60 city-loc-57)
  (= (road-length city-loc-60 city-loc-57) 11)
  ; 2009,910 -> 1907,906
  (road city-loc-57 city-loc-60)
  (= (road-length city-loc-57 city-loc-60) 11)
  ; 476,2208 -> 349,2201
  (road city-loc-63 city-loc-56)
  (= (road-length city-loc-63 city-loc-56) 13)
  ; 349,2201 -> 476,2208
  (road city-loc-56 city-loc-63)
  (= (road-length city-loc-56 city-loc-63) 13)
  ; 2110,2013 -> 1971,2134
  (road city-loc-64 city-loc-25)
  (= (road-length city-loc-64 city-loc-25) 19)
  ; 1971,2134 -> 2110,2013
  (road city-loc-25 city-loc-64)
  (= (road-length city-loc-25 city-loc-64) 19)
  ; 2219,2242 -> 2090,2243
  (road city-loc-65 city-loc-19)
  (= (road-length city-loc-65 city-loc-19) 13)
  ; 2090,2243 -> 2219,2242
  (road city-loc-19 city-loc-65)
  (= (road-length city-loc-19 city-loc-65) 13)
  ; 118,1263 -> 94,1117
  (road city-loc-67 city-loc-5)
  (= (road-length city-loc-67 city-loc-5) 15)
  ; 94,1117 -> 118,1263
  (road city-loc-5 city-loc-67)
  (= (road-length city-loc-5 city-loc-67) 15)
  ; 232,1280 -> 118,1263
  (road city-loc-70 city-loc-67)
  (= (road-length city-loc-70 city-loc-67) 12)
  ; 118,1263 -> 232,1280
  (road city-loc-67 city-loc-70)
  (= (road-length city-loc-67 city-loc-70) 12)
  ; 1126,1266 -> 1141,1437
  (road city-loc-72 city-loc-15)
  (= (road-length city-loc-72 city-loc-15) 18)
  ; 1141,1437 -> 1126,1266
  (road city-loc-15 city-loc-72)
  (= (road-length city-loc-15 city-loc-72) 18)
  ; 1126,1266 -> 1031,1379
  (road city-loc-72 city-loc-42)
  (= (road-length city-loc-72 city-loc-42) 15)
  ; 1031,1379 -> 1126,1266
  (road city-loc-42 city-loc-72)
  (= (road-length city-loc-42 city-loc-72) 15)
  ; 587,135 -> 475,226
  (road city-loc-73 city-loc-24)
  (= (road-length city-loc-73 city-loc-24) 15)
  ; 475,226 -> 587,135
  (road city-loc-24 city-loc-73)
  (= (road-length city-loc-24 city-loc-73) 15)
  ; 12,549 -> 17,649
  (road city-loc-74 city-loc-3)
  (= (road-length city-loc-74 city-loc-3) 10)
  ; 17,649 -> 12,549
  (road city-loc-3 city-loc-74)
  (= (road-length city-loc-3 city-loc-74) 10)
  ; 395,1196 -> 232,1280
  (road city-loc-75 city-loc-70)
  (= (road-length city-loc-75 city-loc-70) 19)
  ; 232,1280 -> 395,1196
  (road city-loc-70 city-loc-75)
  (= (road-length city-loc-70 city-loc-75) 19)
  ; 687,828 -> 662,654
  (road city-loc-76 city-loc-37)
  (= (road-length city-loc-76 city-loc-37) 18)
  ; 662,654 -> 687,828
  (road city-loc-37 city-loc-76)
  (= (road-length city-loc-37 city-loc-76) 18)
  ; 499,2063 -> 476,2208
  (road city-loc-77 city-loc-63)
  (= (road-length city-loc-77 city-loc-63) 15)
  ; 476,2208 -> 499,2063
  (road city-loc-63 city-loc-77)
  (= (road-length city-loc-63 city-loc-77) 15)
  ; 256,1395 -> 262,1534
  (road city-loc-78 city-loc-52)
  (= (road-length city-loc-78 city-loc-52) 14)
  ; 262,1534 -> 256,1395
  (road city-loc-52 city-loc-78)
  (= (road-length city-loc-52 city-loc-78) 14)
  ; 256,1395 -> 232,1280
  (road city-loc-78 city-loc-70)
  (= (road-length city-loc-78 city-loc-70) 12)
  ; 232,1280 -> 256,1395
  (road city-loc-70 city-loc-78)
  (= (road-length city-loc-70 city-loc-78) 12)
  ; 1195,1726 -> 1290,1570
  (road city-loc-79 city-loc-46)
  (= (road-length city-loc-79 city-loc-46) 19)
  ; 1290,1570 -> 1195,1726
  (road city-loc-46 city-loc-79)
  (= (road-length city-loc-46 city-loc-79) 19)
  ; 1692,1224 -> 1804,1281
  (road city-loc-80 city-loc-9)
  (= (road-length city-loc-80 city-loc-9) 13)
  ; 1804,1281 -> 1692,1224
  (road city-loc-9 city-loc-80)
  (= (road-length city-loc-9 city-loc-80) 13)
  ; 1692,1224 -> 1658,1331
  (road city-loc-80 city-loc-50)
  (= (road-length city-loc-80 city-loc-50) 12)
  ; 1658,1331 -> 1692,1224
  (road city-loc-50 city-loc-80)
  (= (road-length city-loc-50 city-loc-80) 12)
  ; 1161,1567 -> 1141,1437
  (road city-loc-81 city-loc-15)
  (= (road-length city-loc-81 city-loc-15) 14)
  ; 1141,1437 -> 1161,1567
  (road city-loc-15 city-loc-81)
  (= (road-length city-loc-15 city-loc-81) 14)
  ; 1161,1567 -> 1290,1570
  (road city-loc-81 city-loc-46)
  (= (road-length city-loc-81 city-loc-46) 13)
  ; 1290,1570 -> 1161,1567
  (road city-loc-46 city-loc-81)
  (= (road-length city-loc-46 city-loc-81) 13)
  ; 1161,1567 -> 1195,1726
  (road city-loc-81 city-loc-79)
  (= (road-length city-loc-81 city-loc-79) 17)
  ; 1195,1726 -> 1161,1567
  (road city-loc-79 city-loc-81)
  (= (road-length city-loc-79 city-loc-81) 17)
  ; 1618,1080 -> 1637,912
  (road city-loc-82 city-loc-38)
  (= (road-length city-loc-82 city-loc-38) 17)
  ; 1637,912 -> 1618,1080
  (road city-loc-38 city-loc-82)
  (= (road-length city-loc-38 city-loc-82) 17)
  ; 1618,1080 -> 1511,999
  (road city-loc-82 city-loc-54)
  (= (road-length city-loc-82 city-loc-54) 14)
  ; 1511,999 -> 1618,1080
  (road city-loc-54 city-loc-82)
  (= (road-length city-loc-54 city-loc-82) 14)
  ; 1618,1080 -> 1692,1224
  (road city-loc-82 city-loc-80)
  (= (road-length city-loc-82 city-loc-80) 17)
  ; 1692,1224 -> 1618,1080
  (road city-loc-80 city-loc-82)
  (= (road-length city-loc-80 city-loc-82) 17)
  ; 2072,180 -> 2110,311
  (road city-loc-83 city-loc-7)
  (= (road-length city-loc-83 city-loc-7) 14)
  ; 2110,311 -> 2072,180
  (road city-loc-7 city-loc-83)
  (= (road-length city-loc-7 city-loc-83) 14)
  ; 2072,180 -> 2075,19
  (road city-loc-83 city-loc-62)
  (= (road-length city-loc-83 city-loc-62) 17)
  ; 2075,19 -> 2072,180
  (road city-loc-62 city-loc-83)
  (= (road-length city-loc-62 city-loc-83) 17)
  ; 100,2036 -> 189,2089
  (road city-loc-85 city-loc-17)
  (= (road-length city-loc-85 city-loc-17) 11)
  ; 189,2089 -> 100,2036
  (road city-loc-17 city-loc-85)
  (= (road-length city-loc-17 city-loc-85) 11)
  ; 100,2036 -> 254,1943
  (road city-loc-85 city-loc-51)
  (= (road-length city-loc-85 city-loc-51) 18)
  ; 254,1943 -> 100,2036
  (road city-loc-51 city-loc-85)
  (= (road-length city-loc-51 city-loc-85) 18)
  ; 1759,1143 -> 1804,1281
  (road city-loc-87 city-loc-9)
  (= (road-length city-loc-87 city-loc-9) 15)
  ; 1804,1281 -> 1759,1143
  (road city-loc-9 city-loc-87)
  (= (road-length city-loc-9 city-loc-87) 15)
  ; 1759,1143 -> 1692,1224
  (road city-loc-87 city-loc-80)
  (= (road-length city-loc-87 city-loc-80) 11)
  ; 1692,1224 -> 1759,1143
  (road city-loc-80 city-loc-87)
  (= (road-length city-loc-80 city-loc-87) 11)
  ; 1759,1143 -> 1618,1080
  (road city-loc-87 city-loc-82)
  (= (road-length city-loc-87 city-loc-82) 16)
  ; 1618,1080 -> 1759,1143
  (road city-loc-82 city-loc-87)
  (= (road-length city-loc-82 city-loc-87) 16)
  ; 1188,421 -> 1040,497
  (road city-loc-88 city-loc-45)
  (= (road-length city-loc-88 city-loc-45) 17)
  ; 1040,497 -> 1188,421
  (road city-loc-45 city-loc-88)
  (= (road-length city-loc-45 city-loc-88) 17)
  ; 1188,421 -> 1093,313
  (road city-loc-88 city-loc-86)
  (= (road-length city-loc-88 city-loc-86) 15)
  ; 1093,313 -> 1188,421
  (road city-loc-86 city-loc-88)
  (= (road-length city-loc-86 city-loc-88) 15)
  ; 1739,99 -> 1786,193
  (road city-loc-90 city-loc-39)
  (= (road-length city-loc-90 city-loc-39) 11)
  ; 1786,193 -> 1739,99
  (road city-loc-39 city-loc-90)
  (= (road-length city-loc-39 city-loc-90) 11)
  ; 1473,23 -> 1446,121
  (road city-loc-91 city-loc-27)
  (= (road-length city-loc-91 city-loc-27) 11)
  ; 1446,121 -> 1473,23
  (road city-loc-27 city-loc-91)
  (= (road-length city-loc-27 city-loc-91) 11)
  ; 48,1408 -> 118,1263
  (road city-loc-92 city-loc-67)
  (= (road-length city-loc-92 city-loc-67) 17)
  ; 118,1263 -> 48,1408
  (road city-loc-67 city-loc-92)
  (= (road-length city-loc-67 city-loc-92) 17)
  ; 1737,935 -> 1637,912
  (road city-loc-93 city-loc-38)
  (= (road-length city-loc-93 city-loc-38) 11)
  ; 1637,912 -> 1737,935
  (road city-loc-38 city-loc-93)
  (= (road-length city-loc-38 city-loc-93) 11)
  ; 1737,935 -> 1907,906
  (road city-loc-93 city-loc-60)
  (= (road-length city-loc-93 city-loc-60) 18)
  ; 1907,906 -> 1737,935
  (road city-loc-60 city-loc-93)
  (= (road-length city-loc-60 city-loc-93) 18)
  ; 1873,627 -> 1746,551
  (road city-loc-94 city-loc-2)
  (= (road-length city-loc-94 city-loc-2) 15)
  ; 1746,551 -> 1873,627
  (road city-loc-2 city-loc-94)
  (= (road-length city-loc-2 city-loc-94) 15)
  ; 1163,707 -> 1235,785
  (road city-loc-95 city-loc-48)
  (= (road-length city-loc-95 city-loc-48) 11)
  ; 1235,785 -> 1163,707
  (road city-loc-48 city-loc-95)
  (= (road-length city-loc-48 city-loc-95) 11)
  ; 1373,1657 -> 1290,1570
  (road city-loc-96 city-loc-46)
  (= (road-length city-loc-96 city-loc-46) 12)
  ; 1290,1570 -> 1373,1657
  (road city-loc-46 city-loc-96)
  (= (road-length city-loc-46 city-loc-96) 12)
  ; 1373,1657 -> 1383,1534
  (road city-loc-96 city-loc-47)
  (= (road-length city-loc-96 city-loc-47) 13)
  ; 1383,1534 -> 1373,1657
  (road city-loc-47 city-loc-96)
  (= (road-length city-loc-47 city-loc-96) 13)
  ; 1703,728 -> 1746,551
  (road city-loc-97 city-loc-2)
  (= (road-length city-loc-97 city-loc-2) 19)
  ; 1746,551 -> 1703,728
  (road city-loc-2 city-loc-97)
  (= (road-length city-loc-2 city-loc-97) 19)
  ; 131,75 -> 43,129
  (road city-loc-98 city-loc-12)
  (= (road-length city-loc-98 city-loc-12) 11)
  ; 43,129 -> 131,75
  (road city-loc-12 city-loc-98)
  (= (road-length city-loc-12 city-loc-98) 11)
  ; 1434,1753 -> 1442,1934
  (road city-loc-99 city-loc-6)
  (= (road-length city-loc-99 city-loc-6) 19)
  ; 1442,1934 -> 1434,1753
  (road city-loc-6 city-loc-99)
  (= (road-length city-loc-6 city-loc-99) 19)
  ; 1434,1753 -> 1554,1748
  (road city-loc-99 city-loc-40)
  (= (road-length city-loc-99 city-loc-40) 12)
  ; 1554,1748 -> 1434,1753
  (road city-loc-40 city-loc-99)
  (= (road-length city-loc-40 city-loc-99) 12)
  ; 1434,1753 -> 1373,1657
  (road city-loc-99 city-loc-96)
  (= (road-length city-loc-99 city-loc-96) 12)
  ; 1373,1657 -> 1434,1753
  (road city-loc-96 city-loc-99)
  (= (road-length city-loc-96 city-loc-99) 12)
  ; 1160,543 -> 1040,497
  (road city-loc-100 city-loc-45)
  (= (road-length city-loc-100 city-loc-45) 13)
  ; 1040,497 -> 1160,543
  (road city-loc-45 city-loc-100)
  (= (road-length city-loc-45 city-loc-100) 13)
  ; 1160,543 -> 1188,421
  (road city-loc-100 city-loc-88)
  (= (road-length city-loc-100 city-loc-88) 13)
  ; 1188,421 -> 1160,543
  (road city-loc-88 city-loc-100)
  (= (road-length city-loc-88 city-loc-100) 13)
  ; 1160,543 -> 1163,707
  (road city-loc-100 city-loc-95)
  (= (road-length city-loc-100 city-loc-95) 17)
  ; 1163,707 -> 1160,543
  (road city-loc-95 city-loc-100)
  (= (road-length city-loc-95 city-loc-100) 17)
  ; 994,393 -> 1040,497
  (road city-loc-101 city-loc-45)
  (= (road-length city-loc-101 city-loc-45) 12)
  ; 1040,497 -> 994,393
  (road city-loc-45 city-loc-101)
  (= (road-length city-loc-45 city-loc-101) 12)
  ; 994,393 -> 1093,313
  (road city-loc-101 city-loc-86)
  (= (road-length city-loc-101 city-loc-86) 13)
  ; 1093,313 -> 994,393
  (road city-loc-86 city-loc-101)
  (= (road-length city-loc-86 city-loc-101) 13)
  ; 1515,202 -> 1446,121
  (road city-loc-102 city-loc-27)
  (= (road-length city-loc-102 city-loc-27) 11)
  ; 1446,121 -> 1515,202
  (road city-loc-27 city-loc-102)
  (= (road-length city-loc-27 city-loc-102) 11)
  ; 1515,202 -> 1473,23
  (road city-loc-102 city-loc-91)
  (= (road-length city-loc-102 city-loc-91) 19)
  ; 1473,23 -> 1515,202
  (road city-loc-91 city-loc-102)
  (= (road-length city-loc-91 city-loc-102) 19)
  ; 1336,1225 -> 1344,1374
  (road city-loc-103 city-loc-30)
  (= (road-length city-loc-103 city-loc-30) 15)
  ; 1344,1374 -> 1336,1225
  (road city-loc-30 city-loc-103)
  (= (road-length city-loc-30 city-loc-103) 15)
  ; 1853,502 -> 1746,551
  (road city-loc-104 city-loc-2)
  (= (road-length city-loc-104 city-loc-2) 12)
  ; 1746,551 -> 1853,502
  (road city-loc-2 city-loc-104)
  (= (road-length city-loc-2 city-loc-104) 12)
  ; 1853,502 -> 1873,627
  (road city-loc-104 city-loc-94)
  (= (road-length city-loc-104 city-loc-94) 13)
  ; 1873,627 -> 1853,502
  (road city-loc-94 city-loc-104)
  (= (road-length city-loc-94 city-loc-104) 13)
  ; 1750,1474 -> 1658,1331
  (road city-loc-105 city-loc-50)
  (= (road-length city-loc-105 city-loc-50) 17)
  ; 1658,1331 -> 1750,1474
  (road city-loc-50 city-loc-105)
  (= (road-length city-loc-50 city-loc-105) 17)
  ; 479,1314 -> 634,1325
  (road city-loc-106 city-loc-49)
  (= (road-length city-loc-106 city-loc-49) 16)
  ; 634,1325 -> 479,1314
  (road city-loc-49 city-loc-106)
  (= (road-length city-loc-49 city-loc-106) 16)
  ; 479,1314 -> 395,1196
  (road city-loc-106 city-loc-75)
  (= (road-length city-loc-106 city-loc-75) 15)
  ; 395,1196 -> 479,1314
  (road city-loc-75 city-loc-106)
  (= (road-length city-loc-75 city-loc-106) 15)
  ; 678,1607 -> 762,1552
  (road city-loc-107 city-loc-68)
  (= (road-length city-loc-107 city-loc-68) 10)
  ; 762,1552 -> 678,1607
  (road city-loc-68 city-loc-107)
  (= (road-length city-loc-68 city-loc-107) 10)
  ; 1519,724 -> 1703,728
  (road city-loc-108 city-loc-97)
  (= (road-length city-loc-108 city-loc-97) 19)
  ; 1703,728 -> 1519,724
  (road city-loc-97 city-loc-108)
  (= (road-length city-loc-97 city-loc-108) 19)
  ; 1914,779 -> 2009,910
  (road city-loc-109 city-loc-57)
  (= (road-length city-loc-109 city-loc-57) 17)
  ; 2009,910 -> 1914,779
  (road city-loc-57 city-loc-109)
  (= (road-length city-loc-57 city-loc-109) 17)
  ; 1914,779 -> 1907,906
  (road city-loc-109 city-loc-60)
  (= (road-length city-loc-109 city-loc-60) 13)
  ; 1907,906 -> 1914,779
  (road city-loc-60 city-loc-109)
  (= (road-length city-loc-60 city-loc-109) 13)
  ; 1914,779 -> 1873,627
  (road city-loc-109 city-loc-94)
  (= (road-length city-loc-109 city-loc-94) 16)
  ; 1873,627 -> 1914,779
  (road city-loc-94 city-loc-109)
  (= (road-length city-loc-94 city-loc-109) 16)
  ; 2122,591 -> 2100,426
  (road city-loc-110 city-loc-28)
  (= (road-length city-loc-110 city-loc-28) 17)
  ; 2100,426 -> 2122,591
  (road city-loc-28 city-loc-110)
  (= (road-length city-loc-28 city-loc-110) 17)
  ; 2122,591 -> 2124,726
  (road city-loc-110 city-loc-59)
  (= (road-length city-loc-110 city-loc-59) 14)
  ; 2124,726 -> 2122,591
  (road city-loc-59 city-loc-110)
  (= (road-length city-loc-59 city-loc-110) 14)
  ; 300,2090 -> 214,2187
  (road city-loc-111 city-loc-4)
  (= (road-length city-loc-111 city-loc-4) 13)
  ; 214,2187 -> 300,2090
  (road city-loc-4 city-loc-111)
  (= (road-length city-loc-4 city-loc-111) 13)
  ; 300,2090 -> 189,2089
  (road city-loc-111 city-loc-17)
  (= (road-length city-loc-111 city-loc-17) 12)
  ; 189,2089 -> 300,2090
  (road city-loc-17 city-loc-111)
  (= (road-length city-loc-17 city-loc-111) 12)
  ; 300,2090 -> 254,1943
  (road city-loc-111 city-loc-51)
  (= (road-length city-loc-111 city-loc-51) 16)
  ; 254,1943 -> 300,2090
  (road city-loc-51 city-loc-111)
  (= (road-length city-loc-51 city-loc-111) 16)
  ; 300,2090 -> 349,2201
  (road city-loc-111 city-loc-56)
  (= (road-length city-loc-111 city-loc-56) 13)
  ; 349,2201 -> 300,2090
  (road city-loc-56 city-loc-111)
  (= (road-length city-loc-56 city-loc-111) 13)
  ; 300,2090 -> 351,1916
  (road city-loc-111 city-loc-58)
  (= (road-length city-loc-111 city-loc-58) 19)
  ; 351,1916 -> 300,2090
  (road city-loc-58 city-loc-111)
  (= (road-length city-loc-58 city-loc-111) 19)
  ; 810,310 -> 902,188
  (road city-loc-112 city-loc-44)
  (= (road-length city-loc-112 city-loc-44) 16)
  ; 902,188 -> 810,310
  (road city-loc-44 city-loc-112)
  (= (road-length city-loc-44 city-loc-112) 16)
  ; 1794,2238 -> 1890,2204
  (road city-loc-113 city-loc-35)
  (= (road-length city-loc-113 city-loc-35) 11)
  ; 1890,2204 -> 1794,2238
  (road city-loc-35 city-loc-113)
  (= (road-length city-loc-35 city-loc-113) 11)
  ; 1344,681 -> 1235,785
  (road city-loc-114 city-loc-48)
  (= (road-length city-loc-114 city-loc-48) 16)
  ; 1235,785 -> 1344,681
  (road city-loc-48 city-loc-114)
  (= (road-length city-loc-48 city-loc-114) 16)
  ; 1344,681 -> 1353,561
  (road city-loc-114 city-loc-61)
  (= (road-length city-loc-114 city-loc-61) 12)
  ; 1353,561 -> 1344,681
  (road city-loc-61 city-loc-114)
  (= (road-length city-loc-61 city-loc-114) 12)
  ; 1344,681 -> 1163,707
  (road city-loc-114 city-loc-95)
  (= (road-length city-loc-114 city-loc-95) 19)
  ; 1163,707 -> 1344,681
  (road city-loc-95 city-loc-114)
  (= (road-length city-loc-95 city-loc-114) 19)
  ; 1344,681 -> 1519,724
  (road city-loc-114 city-loc-108)
  (= (road-length city-loc-114 city-loc-108) 18)
  ; 1519,724 -> 1344,681
  (road city-loc-108 city-loc-114)
  (= (road-length city-loc-108 city-loc-114) 18)
  ; 469,1494 -> 479,1314
  (road city-loc-115 city-loc-106)
  (= (road-length city-loc-115 city-loc-106) 18)
  ; 479,1314 -> 469,1494
  (road city-loc-106 city-loc-115)
  (= (road-length city-loc-106 city-loc-115) 18)
  ; 96,716 -> 17,649
  (road city-loc-116 city-loc-3)
  (= (road-length city-loc-116 city-loc-3) 11)
  ; 17,649 -> 96,716
  (road city-loc-3 city-loc-116)
  (= (road-length city-loc-3 city-loc-116) 11)
  ; 1874,93 -> 1786,193
  (road city-loc-117 city-loc-39)
  (= (road-length city-loc-117 city-loc-39) 14)
  ; 1786,193 -> 1874,93
  (road city-loc-39 city-loc-117)
  (= (road-length city-loc-39 city-loc-117) 14)
  ; 1874,93 -> 1739,99
  (road city-loc-117 city-loc-90)
  (= (road-length city-loc-117 city-loc-90) 14)
  ; 1739,99 -> 1874,93
  (road city-loc-90 city-loc-117)
  (= (road-length city-loc-90 city-loc-117) 14)
  ; 99,1876 -> 254,1943
  (road city-loc-118 city-loc-51)
  (= (road-length city-loc-118 city-loc-51) 17)
  ; 254,1943 -> 99,1876
  (road city-loc-51 city-loc-118)
  (= (road-length city-loc-51 city-loc-118) 17)
  ; 99,1876 -> 100,2036
  (road city-loc-118 city-loc-85)
  (= (road-length city-loc-118 city-loc-85) 16)
  ; 100,2036 -> 99,1876
  (road city-loc-85 city-loc-118)
  (= (road-length city-loc-85 city-loc-118) 16)
  ; 905,1878 -> 724,1878
  (road city-loc-119 city-loc-29)
  (= (road-length city-loc-119 city-loc-29) 19)
  ; 724,1878 -> 905,1878
  (road city-loc-29 city-loc-119)
  (= (road-length city-loc-29 city-loc-119) 19)
  ; 905,1878 -> 815,1834
  (road city-loc-119 city-loc-31)
  (= (road-length city-loc-119 city-loc-31) 10)
  ; 815,1834 -> 905,1878
  (road city-loc-31 city-loc-119)
  (= (road-length city-loc-31 city-loc-119) 10)
  ; 663,1004 -> 734,1118
  (road city-loc-120 city-loc-41)
  (= (road-length city-loc-120 city-loc-41) 14)
  ; 734,1118 -> 663,1004
  (road city-loc-41 city-loc-120)
  (= (road-length city-loc-41 city-loc-120) 14)
  ; 663,1004 -> 687,828
  (road city-loc-120 city-loc-76)
  (= (road-length city-loc-120 city-loc-76) 18)
  ; 687,828 -> 663,1004
  (road city-loc-76 city-loc-120)
  (= (road-length city-loc-76 city-loc-120) 18)
  ; 2085,1468 -> 2191,1448
  (road city-loc-121 city-loc-84)
  (= (road-length city-loc-121 city-loc-84) 11)
  ; 2191,1448 -> 2085,1468
  (road city-loc-84 city-loc-121)
  (= (road-length city-loc-84 city-loc-121) 11)
  ; 977,1271 -> 1031,1379
  (road city-loc-122 city-loc-42)
  (= (road-length city-loc-122 city-loc-42) 13)
  ; 1031,1379 -> 977,1271
  (road city-loc-42 city-loc-122)
  (= (road-length city-loc-42 city-loc-122) 13)
  ; 977,1271 -> 1126,1266
  (road city-loc-122 city-loc-72)
  (= (road-length city-loc-122 city-loc-72) 15)
  ; 1126,1266 -> 977,1271
  (road city-loc-72 city-loc-122)
  (= (road-length city-loc-72 city-loc-122) 15)
  ; 16,1695 -> 184,1692
  (road city-loc-123 city-loc-21)
  (= (road-length city-loc-123 city-loc-21) 17)
  ; 184,1692 -> 16,1695
  (road city-loc-21 city-loc-123)
  (= (road-length city-loc-21 city-loc-123) 17)
  ; 899,1415 -> 1031,1379
  (road city-loc-124 city-loc-42)
  (= (road-length city-loc-124 city-loc-42) 14)
  ; 1031,1379 -> 899,1415
  (road city-loc-42 city-loc-124)
  (= (road-length city-loc-42 city-loc-124) 14)
  ; 899,1415 -> 977,1271
  (road city-loc-124 city-loc-122)
  (= (road-length city-loc-124 city-loc-122) 17)
  ; 977,1271 -> 899,1415
  (road city-loc-122 city-loc-124)
  (= (road-length city-loc-122 city-loc-124) 17)
  ; 1674,1870 -> 1554,1748
  (road city-loc-126 city-loc-40)
  (= (road-length city-loc-126 city-loc-40) 18)
  ; 1554,1748 -> 1674,1870
  (road city-loc-40 city-loc-126)
  (= (road-length city-loc-40 city-loc-126) 18)
  ; 624,2086 -> 499,2063
  (road city-loc-127 city-loc-77)
  (= (road-length city-loc-127 city-loc-77) 13)
  ; 499,2063 -> 624,2086
  (road city-loc-77 city-loc-127)
  (= (road-length city-loc-77 city-loc-127) 13)
  ; 2237,1580 -> 2191,1448
  (road city-loc-128 city-loc-84)
  (= (road-length city-loc-128 city-loc-84) 14)
  ; 2191,1448 -> 2237,1580
  (road city-loc-84 city-loc-128)
  (= (road-length city-loc-84 city-loc-128) 14)
  ; 721,174 -> 902,188
  (road city-loc-130 city-loc-44)
  (= (road-length city-loc-130 city-loc-44) 19)
  ; 902,188 -> 721,174
  (road city-loc-44 city-loc-130)
  (= (road-length city-loc-44 city-loc-130) 19)
  ; 721,174 -> 587,135
  (road city-loc-130 city-loc-73)
  (= (road-length city-loc-130 city-loc-73) 14)
  ; 587,135 -> 721,174
  (road city-loc-73 city-loc-130)
  (= (road-length city-loc-73 city-loc-130) 14)
  ; 721,174 -> 810,310
  (road city-loc-130 city-loc-112)
  (= (road-length city-loc-130 city-loc-112) 17)
  ; 810,310 -> 721,174
  (road city-loc-112 city-loc-130)
  (= (road-length city-loc-112 city-loc-130) 17)
  ; 131,978 -> 94,1117
  (road city-loc-131 city-loc-5)
  (= (road-length city-loc-131 city-loc-5) 15)
  ; 94,1117 -> 131,978
  (road city-loc-5 city-loc-131)
  (= (road-length city-loc-5 city-loc-131) 15)
  ; 131,978 -> 300,991
  (road city-loc-131 city-loc-89)
  (= (road-length city-loc-131 city-loc-89) 17)
  ; 300,991 -> 131,978
  (road city-loc-89 city-loc-131)
  (= (road-length city-loc-89 city-loc-131) 17)
  ; 1522,2126 -> 1621,2060
  (road city-loc-132 city-loc-55)
  (= (road-length city-loc-132 city-loc-55) 12)
  ; 1621,2060 -> 1522,2126
  (road city-loc-55 city-loc-132)
  (= (road-length city-loc-55 city-loc-132) 12)
  ; 1701,2194 -> 1621,2060
  (road city-loc-133 city-loc-55)
  (= (road-length city-loc-133 city-loc-55) 16)
  ; 1621,2060 -> 1701,2194
  (road city-loc-55 city-loc-133)
  (= (road-length city-loc-55 city-loc-133) 16)
  ; 1701,2194 -> 1794,2238
  (road city-loc-133 city-loc-113)
  (= (road-length city-loc-133 city-loc-113) 11)
  ; 1794,2238 -> 1701,2194
  (road city-loc-113 city-loc-133)
  (= (road-length city-loc-113 city-loc-133) 11)
  ; 2021,1738 -> 1905,1622
  (road city-loc-134 city-loc-66)
  (= (road-length city-loc-134 city-loc-66) 17)
  ; 1905,1622 -> 2021,1738
  (road city-loc-66 city-loc-134)
  (= (road-length city-loc-66 city-loc-134) 17)
  ; 950,2195 -> 970,2056
  (road city-loc-135 city-loc-71)
  (= (road-length city-loc-135 city-loc-71) 14)
  ; 970,2056 -> 950,2195
  (road city-loc-71 city-loc-135)
  (= (road-length city-loc-71 city-loc-135) 14)
  ; 996,1165 -> 1126,1266
  (road city-loc-136 city-loc-72)
  (= (road-length city-loc-136 city-loc-72) 17)
  ; 1126,1266 -> 996,1165
  (road city-loc-72 city-loc-136)
  (= (road-length city-loc-72 city-loc-136) 17)
  ; 996,1165 -> 977,1271
  (road city-loc-136 city-loc-122)
  (= (road-length city-loc-136 city-loc-122) 11)
  ; 977,1271 -> 996,1165
  (road city-loc-122 city-loc-136)
  (= (road-length city-loc-122 city-loc-136) 11)
  ; 827,1164 -> 734,1118
  (road city-loc-137 city-loc-41)
  (= (road-length city-loc-137 city-loc-41) 11)
  ; 734,1118 -> 827,1164
  (road city-loc-41 city-loc-137)
  (= (road-length city-loc-41 city-loc-137) 11)
  ; 827,1164 -> 977,1271
  (road city-loc-137 city-loc-122)
  (= (road-length city-loc-137 city-loc-122) 19)
  ; 977,1271 -> 827,1164
  (road city-loc-122 city-loc-137)
  (= (road-length city-loc-122 city-loc-137) 19)
  ; 827,1164 -> 996,1165
  (road city-loc-137 city-loc-136)
  (= (road-length city-loc-137 city-loc-136) 17)
  ; 996,1165 -> 827,1164
  (road city-loc-136 city-loc-137)
  (= (road-length city-loc-136 city-loc-137) 17)
  ; 2223,1925 -> 2110,2013
  (road city-loc-138 city-loc-64)
  (= (road-length city-loc-138 city-loc-64) 15)
  ; 2110,2013 -> 2223,1925
  (road city-loc-64 city-loc-138)
  (= (road-length city-loc-64 city-loc-138) 15)
  ; 1383,2079 -> 1442,1934
  (road city-loc-139 city-loc-6)
  (= (road-length city-loc-139 city-loc-6) 16)
  ; 1442,1934 -> 1383,2079
  (road city-loc-6 city-loc-139)
  (= (road-length city-loc-6 city-loc-139) 16)
  ; 1383,2079 -> 1332,1946
  (road city-loc-139 city-loc-11)
  (= (road-length city-loc-139 city-loc-11) 15)
  ; 1332,1946 -> 1383,2079
  (road city-loc-11 city-loc-139)
  (= (road-length city-loc-11 city-loc-139) 15)
  ; 1383,2079 -> 1227,1990
  (road city-loc-139 city-loc-34)
  (= (road-length city-loc-139 city-loc-34) 18)
  ; 1227,1990 -> 1383,2079
  (road city-loc-34 city-loc-139)
  (= (road-length city-loc-34 city-loc-139) 18)
  ; 1383,2079 -> 1522,2126
  (road city-loc-139 city-loc-132)
  (= (road-length city-loc-139 city-loc-132) 15)
  ; 1522,2126 -> 1383,2079
  (road city-loc-132 city-loc-139)
  (= (road-length city-loc-132 city-loc-139) 15)
  ; 633,1111 -> 734,1118
  (road city-loc-140 city-loc-41)
  (= (road-length city-loc-140 city-loc-41) 11)
  ; 734,1118 -> 633,1111
  (road city-loc-41 city-loc-140)
  (= (road-length city-loc-41 city-loc-140) 11)
  ; 633,1111 -> 663,1004
  (road city-loc-140 city-loc-120)
  (= (road-length city-loc-140 city-loc-120) 12)
  ; 663,1004 -> 633,1111
  (road city-loc-120 city-loc-140)
  (= (road-length city-loc-120 city-loc-140) 12)
  ; 1903,412 -> 1853,502
  (road city-loc-141 city-loc-104)
  (= (road-length city-loc-141 city-loc-104) 11)
  ; 1853,502 -> 1903,412
  (road city-loc-104 city-loc-141)
  (= (road-length city-loc-104 city-loc-141) 11)
  ; 781,684 -> 913,770
  (road city-loc-142 city-loc-8)
  (= (road-length city-loc-142 city-loc-8) 16)
  ; 913,770 -> 781,684
  (road city-loc-8 city-loc-142)
  (= (road-length city-loc-8 city-loc-142) 16)
  ; 781,684 -> 662,654
  (road city-loc-142 city-loc-37)
  (= (road-length city-loc-142 city-loc-37) 13)
  ; 662,654 -> 781,684
  (road city-loc-37 city-loc-142)
  (= (road-length city-loc-37 city-loc-142) 13)
  ; 781,684 -> 687,828
  (road city-loc-142 city-loc-76)
  (= (road-length city-loc-142 city-loc-76) 18)
  ; 687,828 -> 781,684
  (road city-loc-76 city-loc-142)
  (= (road-length city-loc-76 city-loc-142) 18)
  ; 1852,323 -> 1786,193
  (road city-loc-143 city-loc-39)
  (= (road-length city-loc-143 city-loc-39) 15)
  ; 1786,193 -> 1852,323
  (road city-loc-39 city-loc-143)
  (= (road-length city-loc-39 city-loc-143) 15)
  ; 1852,323 -> 1700,292
  (road city-loc-143 city-loc-43)
  (= (road-length city-loc-143 city-loc-43) 16)
  ; 1700,292 -> 1852,323
  (road city-loc-43 city-loc-143)
  (= (road-length city-loc-43 city-loc-143) 16)
  ; 1852,323 -> 1853,502
  (road city-loc-143 city-loc-104)
  (= (road-length city-loc-143 city-loc-104) 18)
  ; 1853,502 -> 1852,323
  (road city-loc-104 city-loc-143)
  (= (road-length city-loc-104 city-loc-143) 18)
  ; 1852,323 -> 1903,412
  (road city-loc-143 city-loc-141)
  (= (road-length city-loc-143 city-loc-141) 11)
  ; 1903,412 -> 1852,323
  (road city-loc-141 city-loc-143)
  (= (road-length city-loc-141 city-loc-143) 11)
  ; 362,99 -> 475,226
  (road city-loc-144 city-loc-24)
  (= (road-length city-loc-144 city-loc-24) 17)
  ; 475,226 -> 362,99
  (road city-loc-24 city-loc-144)
  (= (road-length city-loc-24 city-loc-144) 17)
  ; 362,99 -> 336,198
  (road city-loc-144 city-loc-33)
  (= (road-length city-loc-144 city-loc-33) 11)
  ; 336,198 -> 362,99
  (road city-loc-33 city-loc-144)
  (= (road-length city-loc-33 city-loc-144) 11)
  ; 391,371 -> 475,226
  (road city-loc-145 city-loc-24)
  (= (road-length city-loc-145 city-loc-24) 17)
  ; 475,226 -> 391,371
  (road city-loc-24 city-loc-145)
  (= (road-length city-loc-24 city-loc-145) 17)
  ; 391,371 -> 336,198
  (road city-loc-145 city-loc-33)
  (= (road-length city-loc-145 city-loc-33) 19)
  ; 336,198 -> 391,371
  (road city-loc-33 city-loc-145)
  (= (road-length city-loc-33 city-loc-145) 19)
  ; 1434,1085 -> 1511,999
  (road city-loc-146 city-loc-54)
  (= (road-length city-loc-146 city-loc-54) 12)
  ; 1511,999 -> 1434,1085
  (road city-loc-54 city-loc-146)
  (= (road-length city-loc-54 city-loc-146) 12)
  ; 1434,1085 -> 1618,1080
  (road city-loc-146 city-loc-82)
  (= (road-length city-loc-146 city-loc-82) 19)
  ; 1618,1080 -> 1434,1085
  (road city-loc-82 city-loc-146)
  (= (road-length city-loc-82 city-loc-146) 19)
  ; 1434,1085 -> 1336,1225
  (road city-loc-146 city-loc-103)
  (= (road-length city-loc-146 city-loc-103) 18)
  ; 1336,1225 -> 1434,1085
  (road city-loc-103 city-loc-146)
  (= (road-length city-loc-103 city-loc-146) 18)
  ; 1511,1625 -> 1554,1748
  (road city-loc-147 city-loc-40)
  (= (road-length city-loc-147 city-loc-40) 13)
  ; 1554,1748 -> 1511,1625
  (road city-loc-40 city-loc-147)
  (= (road-length city-loc-40 city-loc-147) 13)
  ; 1511,1625 -> 1383,1534
  (road city-loc-147 city-loc-47)
  (= (road-length city-loc-147 city-loc-47) 16)
  ; 1383,1534 -> 1511,1625
  (road city-loc-47 city-loc-147)
  (= (road-length city-loc-47 city-loc-147) 16)
  ; 1511,1625 -> 1373,1657
  (road city-loc-147 city-loc-96)
  (= (road-length city-loc-147 city-loc-96) 15)
  ; 1373,1657 -> 1511,1625
  (road city-loc-96 city-loc-147)
  (= (road-length city-loc-96 city-loc-147) 15)
  ; 1511,1625 -> 1434,1753
  (road city-loc-147 city-loc-99)
  (= (road-length city-loc-147 city-loc-99) 15)
  ; 1434,1753 -> 1511,1625
  (road city-loc-99 city-loc-147)
  (= (road-length city-loc-99 city-loc-147) 15)
  ; 1658,618 -> 1746,551
  (road city-loc-148 city-loc-2)
  (= (road-length city-loc-148 city-loc-2) 12)
  ; 1746,551 -> 1658,618
  (road city-loc-2 city-loc-148)
  (= (road-length city-loc-2 city-loc-148) 12)
  ; 1658,618 -> 1602,500
  (road city-loc-148 city-loc-36)
  (= (road-length city-loc-148 city-loc-36) 14)
  ; 1602,500 -> 1658,618
  (road city-loc-36 city-loc-148)
  (= (road-length city-loc-36 city-loc-148) 14)
  ; 1658,618 -> 1703,728
  (road city-loc-148 city-loc-97)
  (= (road-length city-loc-148 city-loc-97) 12)
  ; 1703,728 -> 1658,618
  (road city-loc-97 city-loc-148)
  (= (road-length city-loc-97 city-loc-148) 12)
  ; 1658,618 -> 1519,724
  (road city-loc-148 city-loc-108)
  (= (road-length city-loc-148 city-loc-108) 18)
  ; 1519,724 -> 1658,618
  (road city-loc-108 city-loc-148)
  (= (road-length city-loc-108 city-loc-148) 18)
  ; 1856,1457 -> 1804,1281
  (road city-loc-149 city-loc-9)
  (= (road-length city-loc-149 city-loc-9) 19)
  ; 1804,1281 -> 1856,1457
  (road city-loc-9 city-loc-149)
  (= (road-length city-loc-9 city-loc-149) 19)
  ; 1856,1457 -> 1905,1622
  (road city-loc-149 city-loc-66)
  (= (road-length city-loc-149 city-loc-66) 18)
  ; 1905,1622 -> 1856,1457
  (road city-loc-66 city-loc-149)
  (= (road-length city-loc-66 city-loc-149) 18)
  ; 1856,1457 -> 1750,1474
  (road city-loc-149 city-loc-105)
  (= (road-length city-loc-149 city-loc-105) 11)
  ; 1750,1474 -> 1856,1457
  (road city-loc-105 city-loc-149)
  (= (road-length city-loc-105 city-loc-149) 11)
  ; 559,1898 -> 581,1773
  (road city-loc-150 city-loc-18)
  (= (road-length city-loc-150 city-loc-18) 13)
  ; 581,1773 -> 559,1898
  (road city-loc-18 city-loc-150)
  (= (road-length city-loc-18 city-loc-150) 13)
  ; 559,1898 -> 724,1878
  (road city-loc-150 city-loc-29)
  (= (road-length city-loc-150 city-loc-29) 17)
  ; 724,1878 -> 559,1898
  (road city-loc-29 city-loc-150)
  (= (road-length city-loc-29 city-loc-150) 17)
  ; 559,1898 -> 499,2063
  (road city-loc-150 city-loc-77)
  (= (road-length city-loc-150 city-loc-77) 18)
  ; 499,2063 -> 559,1898
  (road city-loc-77 city-loc-150)
  (= (road-length city-loc-77 city-loc-150) 18)
  ; 165,804 -> 96,716
  (road city-loc-151 city-loc-116)
  (= (road-length city-loc-151 city-loc-116) 12)
  ; 96,716 -> 165,804
  (road city-loc-116 city-loc-151)
  (= (road-length city-loc-116 city-loc-151) 12)
  ; 165,804 -> 131,978
  (road city-loc-151 city-loc-131)
  (= (road-length city-loc-151 city-loc-131) 18)
  ; 131,978 -> 165,804
  (road city-loc-131 city-loc-151)
  (= (road-length city-loc-131 city-loc-151) 18)
  ; 1100,129 -> 1093,313
  (road city-loc-152 city-loc-86)
  (= (road-length city-loc-152 city-loc-86) 19)
  ; 1093,313 -> 1100,129
  (road city-loc-86 city-loc-152)
  (= (road-length city-loc-86 city-loc-152) 19)
  ; 250,143 -> 336,198
  (road city-loc-153 city-loc-33)
  (= (road-length city-loc-153 city-loc-33) 11)
  ; 336,198 -> 250,143
  (road city-loc-33 city-loc-153)
  (= (road-length city-loc-33 city-loc-153) 11)
  ; 250,143 -> 131,75
  (road city-loc-153 city-loc-98)
  (= (road-length city-loc-153 city-loc-98) 14)
  ; 131,75 -> 250,143
  (road city-loc-98 city-loc-153)
  (= (road-length city-loc-98 city-loc-153) 14)
  ; 250,143 -> 362,99
  (road city-loc-153 city-loc-144)
  (= (road-length city-loc-153 city-loc-144) 12)
  ; 362,99 -> 250,143
  (road city-loc-144 city-loc-153)
  (= (road-length city-loc-144 city-loc-153) 12)
  ; 1960,258 -> 2110,311
  (road city-loc-154 city-loc-7)
  (= (road-length city-loc-154 city-loc-7) 16)
  ; 2110,311 -> 1960,258
  (road city-loc-7 city-loc-154)
  (= (road-length city-loc-7 city-loc-154) 16)
  ; 1960,258 -> 2072,180
  (road city-loc-154 city-loc-83)
  (= (road-length city-loc-154 city-loc-83) 14)
  ; 2072,180 -> 1960,258
  (road city-loc-83 city-loc-154)
  (= (road-length city-loc-83 city-loc-154) 14)
  ; 1960,258 -> 1903,412
  (road city-loc-154 city-loc-141)
  (= (road-length city-loc-154 city-loc-141) 17)
  ; 1903,412 -> 1960,258
  (road city-loc-141 city-loc-154)
  (= (road-length city-loc-141 city-loc-154) 17)
  ; 1960,258 -> 1852,323
  (road city-loc-154 city-loc-143)
  (= (road-length city-loc-154 city-loc-143) 13)
  ; 1852,323 -> 1960,258
  (road city-loc-143 city-loc-154)
  (= (road-length city-loc-143 city-loc-154) 13)
  ; 2209,2106 -> 2090,2243
  (road city-loc-155 city-loc-19)
  (= (road-length city-loc-155 city-loc-19) 19)
  ; 2090,2243 -> 2209,2106
  (road city-loc-19 city-loc-155)
  (= (road-length city-loc-19 city-loc-155) 19)
  ; 2209,2106 -> 2110,2013
  (road city-loc-155 city-loc-64)
  (= (road-length city-loc-155 city-loc-64) 14)
  ; 2110,2013 -> 2209,2106
  (road city-loc-64 city-loc-155)
  (= (road-length city-loc-64 city-loc-155) 14)
  ; 2209,2106 -> 2219,2242
  (road city-loc-155 city-loc-65)
  (= (road-length city-loc-155 city-loc-65) 14)
  ; 2219,2242 -> 2209,2106
  (road city-loc-65 city-loc-155)
  (= (road-length city-loc-65 city-loc-155) 14)
  ; 2209,2106 -> 2223,1925
  (road city-loc-155 city-loc-138)
  (= (road-length city-loc-155 city-loc-138) 19)
  ; 2223,1925 -> 2209,2106
  (road city-loc-138 city-loc-155)
  (= (road-length city-loc-138 city-loc-155) 19)
  ; 1891,1196 -> 2007,1115
  (road city-loc-156 city-loc-1)
  (= (road-length city-loc-156 city-loc-1) 15)
  ; 2007,1115 -> 1891,1196
  (road city-loc-1 city-loc-156)
  (= (road-length city-loc-1 city-loc-156) 15)
  ; 1891,1196 -> 1804,1281
  (road city-loc-156 city-loc-9)
  (= (road-length city-loc-156 city-loc-9) 13)
  ; 1804,1281 -> 1891,1196
  (road city-loc-9 city-loc-156)
  (= (road-length city-loc-9 city-loc-156) 13)
  ; 1891,1196 -> 1951,1280
  (road city-loc-156 city-loc-22)
  (= (road-length city-loc-156 city-loc-22) 11)
  ; 1951,1280 -> 1891,1196
  (road city-loc-22 city-loc-156)
  (= (road-length city-loc-22 city-loc-156) 11)
  ; 1891,1196 -> 1759,1143
  (road city-loc-156 city-loc-87)
  (= (road-length city-loc-156 city-loc-87) 15)
  ; 1759,1143 -> 1891,1196
  (road city-loc-87 city-loc-156)
  (= (road-length city-loc-87 city-loc-156) 15)
  ; 882,1624 -> 762,1552
  (road city-loc-157 city-loc-68)
  (= (road-length city-loc-157 city-loc-68) 14)
  ; 762,1552 -> 882,1624
  (road city-loc-68 city-loc-157)
  (= (road-length city-loc-68 city-loc-157) 14)
  ; 450,1754 -> 581,1773
  (road city-loc-158 city-loc-18)
  (= (road-length city-loc-158 city-loc-18) 14)
  ; 581,1773 -> 450,1754
  (road city-loc-18 city-loc-158)
  (= (road-length city-loc-18 city-loc-158) 14)
  ; 450,1754 -> 339,1702
  (road city-loc-158 city-loc-32)
  (= (road-length city-loc-158 city-loc-32) 13)
  ; 339,1702 -> 450,1754
  (road city-loc-32 city-loc-158)
  (= (road-length city-loc-32 city-loc-158) 13)
  ; 450,1754 -> 559,1898
  (road city-loc-158 city-loc-150)
  (= (road-length city-loc-158 city-loc-150) 19)
  ; 559,1898 -> 450,1754
  (road city-loc-150 city-loc-158)
  (= (road-length city-loc-150 city-loc-158) 19)
  ; 98,459 -> 12,549
  (road city-loc-159 city-loc-74)
  (= (road-length city-loc-159 city-loc-74) 13)
  ; 12,549 -> 98,459
  (road city-loc-74 city-loc-159)
  (= (road-length city-loc-74 city-loc-159) 13)
  ; 98,459 -> 217,545
  (road city-loc-159 city-loc-129)
  (= (road-length city-loc-159 city-loc-129) 15)
  ; 217,545 -> 98,459
  (road city-loc-129 city-loc-159)
  (= (road-length city-loc-129 city-loc-159) 15)
  ; 155,306 -> 98,459
  (road city-loc-160 city-loc-159)
  (= (road-length city-loc-160 city-loc-159) 17)
  ; 98,459 -> 155,306
  (road city-loc-159 city-loc-160)
  (= (road-length city-loc-159 city-loc-160) 17)
  ; 1874,1854 -> 1845,2004
  (road city-loc-161 city-loc-23)
  (= (road-length city-loc-161 city-loc-23) 16)
  ; 1845,2004 -> 1874,1854
  (road city-loc-23 city-loc-161)
  (= (road-length city-loc-23 city-loc-161) 16)
  ; 1585,129 -> 1446,121
  (road city-loc-162 city-loc-27)
  (= (road-length city-loc-162 city-loc-27) 14)
  ; 1446,121 -> 1585,129
  (road city-loc-27 city-loc-162)
  (= (road-length city-loc-27 city-loc-162) 14)
  ; 1585,129 -> 1739,99
  (road city-loc-162 city-loc-90)
  (= (road-length city-loc-162 city-loc-90) 16)
  ; 1739,99 -> 1585,129
  (road city-loc-90 city-loc-162)
  (= (road-length city-loc-90 city-loc-162) 16)
  ; 1585,129 -> 1473,23
  (road city-loc-162 city-loc-91)
  (= (road-length city-loc-162 city-loc-91) 16)
  ; 1473,23 -> 1585,129
  (road city-loc-91 city-loc-162)
  (= (road-length city-loc-91 city-loc-162) 16)
  ; 1585,129 -> 1515,202
  (road city-loc-162 city-loc-102)
  (= (road-length city-loc-162 city-loc-102) 11)
  ; 1515,202 -> 1585,129
  (road city-loc-102 city-loc-162)
  (= (road-length city-loc-102 city-loc-162) 11)
  ; 1020,798 -> 913,770
  (road city-loc-163 city-loc-8)
  (= (road-length city-loc-163 city-loc-8) 12)
  ; 913,770 -> 1020,798
  (road city-loc-8 city-loc-163)
  (= (road-length city-loc-8 city-loc-163) 12)
  ; 1020,798 -> 919,883
  (road city-loc-163 city-loc-53)
  (= (road-length city-loc-163 city-loc-53) 14)
  ; 919,883 -> 1020,798
  (road city-loc-53 city-loc-163)
  (= (road-length city-loc-53 city-loc-163) 14)
  ; 1020,798 -> 1163,707
  (road city-loc-163 city-loc-95)
  (= (road-length city-loc-163 city-loc-95) 17)
  ; 1163,707 -> 1020,798
  (road city-loc-95 city-loc-163)
  (= (road-length city-loc-95 city-loc-163) 17)
  ; 1799,1585 -> 1905,1622
  (road city-loc-164 city-loc-66)
  (= (road-length city-loc-164 city-loc-66) 12)
  ; 1905,1622 -> 1799,1585
  (road city-loc-66 city-loc-164)
  (= (road-length city-loc-66 city-loc-164) 12)
  ; 1799,1585 -> 1750,1474
  (road city-loc-164 city-loc-105)
  (= (road-length city-loc-164 city-loc-105) 13)
  ; 1750,1474 -> 1799,1585
  (road city-loc-105 city-loc-164)
  (= (road-length city-loc-105 city-loc-164) 13)
  ; 1799,1585 -> 1856,1457
  (road city-loc-164 city-loc-149)
  (= (road-length city-loc-164 city-loc-149) 14)
  ; 1856,1457 -> 1799,1585
  (road city-loc-149 city-loc-164)
  (= (road-length city-loc-149 city-loc-164) 14)
  ; 511,35 -> 587,135
  (road city-loc-165 city-loc-73)
  (= (road-length city-loc-165 city-loc-73) 13)
  ; 587,135 -> 511,35
  (road city-loc-73 city-loc-165)
  (= (road-length city-loc-73 city-loc-165) 13)
  ; 511,35 -> 362,99
  (road city-loc-165 city-loc-144)
  (= (road-length city-loc-165 city-loc-144) 17)
  ; 362,99 -> 511,35
  (road city-loc-144 city-loc-165)
  (= (road-length city-loc-144 city-loc-165) 17)
  ; 950,1741 -> 815,1834
  (road city-loc-166 city-loc-31)
  (= (road-length city-loc-166 city-loc-31) 17)
  ; 815,1834 -> 950,1741
  (road city-loc-31 city-loc-166)
  (= (road-length city-loc-31 city-loc-166) 17)
  ; 950,1741 -> 905,1878
  (road city-loc-166 city-loc-119)
  (= (road-length city-loc-166 city-loc-119) 15)
  ; 905,1878 -> 950,1741
  (road city-loc-119 city-loc-166)
  (= (road-length city-loc-119 city-loc-166) 15)
  ; 950,1741 -> 882,1624
  (road city-loc-166 city-loc-157)
  (= (road-length city-loc-166 city-loc-157) 14)
  ; 882,1624 -> 950,1741
  (road city-loc-157 city-loc-166)
  (= (road-length city-loc-157 city-loc-166) 14)
  ; 781,520 -> 662,654
  (road city-loc-167 city-loc-37)
  (= (road-length city-loc-167 city-loc-37) 18)
  ; 662,654 -> 781,520
  (road city-loc-37 city-loc-167)
  (= (road-length city-loc-37 city-loc-167) 18)
  ; 781,520 -> 781,684
  (road city-loc-167 city-loc-142)
  (= (road-length city-loc-167 city-loc-142) 17)
  ; 781,684 -> 781,520
  (road city-loc-142 city-loc-167)
  (= (road-length city-loc-142 city-loc-167) 17)
  ; 1238,898 -> 1375,892
  (road city-loc-169 city-loc-10)
  (= (road-length city-loc-169 city-loc-10) 14)
  ; 1375,892 -> 1238,898
  (road city-loc-10 city-loc-169)
  (= (road-length city-loc-10 city-loc-169) 14)
  ; 1238,898 -> 1222,1000
  (road city-loc-169 city-loc-14)
  (= (road-length city-loc-169 city-loc-14) 11)
  ; 1222,1000 -> 1238,898
  (road city-loc-14 city-loc-169)
  (= (road-length city-loc-14 city-loc-169) 11)
  ; 1238,898 -> 1235,785
  (road city-loc-169 city-loc-48)
  (= (road-length city-loc-169 city-loc-48) 12)
  ; 1235,785 -> 1238,898
  (road city-loc-48 city-loc-169)
  (= (road-length city-loc-48 city-loc-169) 12)
  ; 211,713 -> 96,716
  (road city-loc-170 city-loc-116)
  (= (road-length city-loc-170 city-loc-116) 12)
  ; 96,716 -> 211,713
  (road city-loc-116 city-loc-170)
  (= (road-length city-loc-116 city-loc-170) 12)
  ; 211,713 -> 217,545
  (road city-loc-170 city-loc-129)
  (= (road-length city-loc-170 city-loc-129) 17)
  ; 217,545 -> 211,713
  (road city-loc-129 city-loc-170)
  (= (road-length city-loc-129 city-loc-170) 17)
  ; 211,713 -> 165,804
  (road city-loc-170 city-loc-151)
  (= (road-length city-loc-170 city-loc-151) 11)
  ; 165,804 -> 211,713
  (road city-loc-151 city-loc-170)
  (= (road-length city-loc-151 city-loc-170) 11)
  ; 900,354 -> 902,188
  (road city-loc-171 city-loc-44)
  (= (road-length city-loc-171 city-loc-44) 17)
  ; 902,188 -> 900,354
  (road city-loc-44 city-loc-171)
  (= (road-length city-loc-44 city-loc-171) 17)
  ; 900,354 -> 994,393
  (road city-loc-171 city-loc-101)
  (= (road-length city-loc-171 city-loc-101) 11)
  ; 994,393 -> 900,354
  (road city-loc-101 city-loc-171)
  (= (road-length city-loc-101 city-loc-171) 11)
  ; 900,354 -> 810,310
  (road city-loc-171 city-loc-112)
  (= (road-length city-loc-171 city-loc-112) 10)
  ; 810,310 -> 900,354
  (road city-loc-112 city-loc-171)
  (= (road-length city-loc-112 city-loc-171) 10)
  ; 1240,1349 -> 1141,1437
  (road city-loc-172 city-loc-15)
  (= (road-length city-loc-172 city-loc-15) 14)
  ; 1141,1437 -> 1240,1349
  (road city-loc-15 city-loc-172)
  (= (road-length city-loc-15 city-loc-172) 14)
  ; 1240,1349 -> 1344,1374
  (road city-loc-172 city-loc-30)
  (= (road-length city-loc-172 city-loc-30) 11)
  ; 1344,1374 -> 1240,1349
  (road city-loc-30 city-loc-172)
  (= (road-length city-loc-30 city-loc-172) 11)
  ; 1240,1349 -> 1126,1266
  (road city-loc-172 city-loc-72)
  (= (road-length city-loc-172 city-loc-72) 15)
  ; 1126,1266 -> 1240,1349
  (road city-loc-72 city-loc-172)
  (= (road-length city-loc-72 city-loc-172) 15)
  ; 1240,1349 -> 1336,1225
  (road city-loc-172 city-loc-103)
  (= (road-length city-loc-172 city-loc-103) 16)
  ; 1336,1225 -> 1240,1349
  (road city-loc-103 city-loc-172)
  (= (road-length city-loc-103 city-loc-172) 16)
  ; 2248,812 -> 2133,932
  (road city-loc-173 city-loc-20)
  (= (road-length city-loc-173 city-loc-20) 17)
  ; 2133,932 -> 2248,812
  (road city-loc-20 city-loc-173)
  (= (road-length city-loc-20 city-loc-173) 17)
  ; 2248,812 -> 2124,726
  (road city-loc-173 city-loc-59)
  (= (road-length city-loc-173 city-loc-59) 16)
  ; 2124,726 -> 2248,812
  (road city-loc-59 city-loc-173)
  (= (road-length city-loc-59 city-loc-173) 16)
  ; 268,862 -> 300,991
  (road city-loc-174 city-loc-89)
  (= (road-length city-loc-174 city-loc-89) 14)
  ; 300,991 -> 268,862
  (road city-loc-89 city-loc-174)
  (= (road-length city-loc-89 city-loc-174) 14)
  ; 268,862 -> 131,978
  (road city-loc-174 city-loc-131)
  (= (road-length city-loc-174 city-loc-131) 18)
  ; 131,978 -> 268,862
  (road city-loc-131 city-loc-174)
  (= (road-length city-loc-131 city-loc-174) 18)
  ; 268,862 -> 165,804
  (road city-loc-174 city-loc-151)
  (= (road-length city-loc-174 city-loc-151) 12)
  ; 165,804 -> 268,862
  (road city-loc-151 city-loc-174)
  (= (road-length city-loc-151 city-loc-174) 12)
  ; 268,862 -> 211,713
  (road city-loc-174 city-loc-170)
  (= (road-length city-loc-174 city-loc-170) 16)
  ; 211,713 -> 268,862
  (road city-loc-170 city-loc-174)
  (= (road-length city-loc-170 city-loc-174) 16)
  ; 1519,1327 -> 1344,1374
  (road city-loc-175 city-loc-30)
  (= (road-length city-loc-175 city-loc-30) 19)
  ; 1344,1374 -> 1519,1327
  (road city-loc-30 city-loc-175)
  (= (road-length city-loc-30 city-loc-175) 19)
  ; 1519,1327 -> 1658,1331
  (road city-loc-175 city-loc-50)
  (= (road-length city-loc-175 city-loc-50) 14)
  ; 1658,1331 -> 1519,1327
  (road city-loc-50 city-loc-175)
  (= (road-length city-loc-50 city-loc-175) 14)
  ; 1887,1072 -> 2007,1115
  (road city-loc-176 city-loc-1)
  (= (road-length city-loc-176 city-loc-1) 13)
  ; 2007,1115 -> 1887,1072
  (road city-loc-1 city-loc-176)
  (= (road-length city-loc-1 city-loc-176) 13)
  ; 1887,1072 -> 1907,906
  (road city-loc-176 city-loc-60)
  (= (road-length city-loc-176 city-loc-60) 17)
  ; 1907,906 -> 1887,1072
  (road city-loc-60 city-loc-176)
  (= (road-length city-loc-60 city-loc-176) 17)
  ; 1887,1072 -> 1759,1143
  (road city-loc-176 city-loc-87)
  (= (road-length city-loc-176 city-loc-87) 15)
  ; 1759,1143 -> 1887,1072
  (road city-loc-87 city-loc-176)
  (= (road-length city-loc-87 city-loc-176) 15)
  ; 1887,1072 -> 1891,1196
  (road city-loc-176 city-loc-156)
  (= (road-length city-loc-176 city-loc-156) 13)
  ; 1891,1196 -> 1887,1072
  (road city-loc-156 city-loc-176)
  (= (road-length city-loc-156 city-loc-176) 13)
  ; 1330,109 -> 1446,121
  (road city-loc-177 city-loc-27)
  (= (road-length city-loc-177 city-loc-27) 12)
  ; 1446,121 -> 1330,109
  (road city-loc-27 city-loc-177)
  (= (road-length city-loc-27 city-loc-177) 12)
  ; 1330,109 -> 1473,23
  (road city-loc-177 city-loc-91)
  (= (road-length city-loc-177 city-loc-91) 17)
  ; 1473,23 -> 1330,109
  (road city-loc-91 city-loc-177)
  (= (road-length city-loc-91 city-loc-177) 17)
  ; 339,745 -> 451,819
  (road city-loc-178 city-loc-125)
  (= (road-length city-loc-178 city-loc-125) 14)
  ; 451,819 -> 339,745
  (road city-loc-125 city-loc-178)
  (= (road-length city-loc-125 city-loc-178) 14)
  ; 339,745 -> 165,804
  (road city-loc-178 city-loc-151)
  (= (road-length city-loc-178 city-loc-151) 19)
  ; 165,804 -> 339,745
  (road city-loc-151 city-loc-178)
  (= (road-length city-loc-151 city-loc-178) 19)
  ; 339,745 -> 423,635
  (road city-loc-178 city-loc-168)
  (= (road-length city-loc-178 city-loc-168) 14)
  ; 423,635 -> 339,745
  (road city-loc-168 city-loc-178)
  (= (road-length city-loc-168 city-loc-178) 14)
  ; 339,745 -> 211,713
  (road city-loc-178 city-loc-170)
  (= (road-length city-loc-178 city-loc-170) 14)
  ; 211,713 -> 339,745
  (road city-loc-170 city-loc-178)
  (= (road-length city-loc-170 city-loc-178) 14)
  ; 339,745 -> 268,862
  (road city-loc-178 city-loc-174)
  (= (road-length city-loc-178 city-loc-174) 14)
  ; 268,862 -> 339,745
  (road city-loc-174 city-loc-178)
  (= (road-length city-loc-174 city-loc-178) 14)
  ; 1044,1914 -> 970,2056
  (road city-loc-179 city-loc-71)
  (= (road-length city-loc-179 city-loc-71) 16)
  ; 970,2056 -> 1044,1914
  (road city-loc-71 city-loc-179)
  (= (road-length city-loc-71 city-loc-179) 16)
  ; 1044,1914 -> 905,1878
  (road city-loc-179 city-loc-119)
  (= (road-length city-loc-179 city-loc-119) 15)
  ; 905,1878 -> 1044,1914
  (road city-loc-119 city-loc-179)
  (= (road-length city-loc-119 city-loc-179) 15)
  ; 977,686 -> 913,770
  (road city-loc-180 city-loc-8)
  (= (road-length city-loc-180 city-loc-8) 11)
  ; 913,770 -> 977,686
  (road city-loc-8 city-loc-180)
  (= (road-length city-loc-8 city-loc-180) 11)
  ; 977,686 -> 1020,798
  (road city-loc-180 city-loc-163)
  (= (road-length city-loc-180 city-loc-163) 12)
  ; 1020,798 -> 977,686
  (road city-loc-163 city-loc-180)
  (= (road-length city-loc-163 city-loc-180) 12)
  ; 248,1795 -> 184,1692
  (road city-loc-181 city-loc-21)
  (= (road-length city-loc-181 city-loc-21) 13)
  ; 184,1692 -> 248,1795
  (road city-loc-21 city-loc-181)
  (= (road-length city-loc-21 city-loc-181) 13)
  ; 248,1795 -> 339,1702
  (road city-loc-181 city-loc-32)
  (= (road-length city-loc-181 city-loc-32) 13)
  ; 339,1702 -> 248,1795
  (road city-loc-32 city-loc-181)
  (= (road-length city-loc-32 city-loc-181) 13)
  ; 248,1795 -> 254,1943
  (road city-loc-181 city-loc-51)
  (= (road-length city-loc-181 city-loc-51) 15)
  ; 254,1943 -> 248,1795
  (road city-loc-51 city-loc-181)
  (= (road-length city-loc-51 city-loc-181) 15)
  ; 248,1795 -> 351,1916
  (road city-loc-181 city-loc-58)
  (= (road-length city-loc-181 city-loc-58) 16)
  ; 351,1916 -> 248,1795
  (road city-loc-58 city-loc-181)
  (= (road-length city-loc-58 city-loc-181) 16)
  ; 248,1795 -> 99,1876
  (road city-loc-181 city-loc-118)
  (= (road-length city-loc-181 city-loc-118) 17)
  ; 99,1876 -> 248,1795
  (road city-loc-118 city-loc-181)
  (= (road-length city-loc-118 city-loc-181) 17)
  ; 770,38 -> 721,174
  (road city-loc-182 city-loc-130)
  (= (road-length city-loc-182 city-loc-130) 15)
  ; 721,174 -> 770,38
  (road city-loc-130 city-loc-182)
  (= (road-length city-loc-130 city-loc-182) 15)
  ; 73,249 -> 43,129
  (road city-loc-183 city-loc-12)
  (= (road-length city-loc-183 city-loc-12) 13)
  ; 43,129 -> 73,249
  (road city-loc-12 city-loc-183)
  (= (road-length city-loc-12 city-loc-183) 13)
  ; 73,249 -> 131,75
  (road city-loc-183 city-loc-98)
  (= (road-length city-loc-183 city-loc-98) 19)
  ; 131,75 -> 73,249
  (road city-loc-98 city-loc-183)
  (= (road-length city-loc-98 city-loc-183) 19)
  ; 73,249 -> 155,306
  (road city-loc-183 city-loc-160)
  (= (road-length city-loc-183 city-loc-160) 10)
  ; 155,306 -> 73,249
  (road city-loc-160 city-loc-183)
  (= (road-length city-loc-160 city-loc-183) 10)
  ; 1381,1850 -> 1442,1934
  (road city-loc-184 city-loc-6)
  (= (road-length city-loc-184 city-loc-6) 11)
  ; 1442,1934 -> 1381,1850
  (road city-loc-6 city-loc-184)
  (= (road-length city-loc-6 city-loc-184) 11)
  ; 1381,1850 -> 1332,1946
  (road city-loc-184 city-loc-11)
  (= (road-length city-loc-184 city-loc-11) 11)
  ; 1332,1946 -> 1381,1850
  (road city-loc-11 city-loc-184)
  (= (road-length city-loc-11 city-loc-184) 11)
  ; 1381,1850 -> 1434,1753
  (road city-loc-184 city-loc-99)
  (= (road-length city-loc-184 city-loc-99) 12)
  ; 1434,1753 -> 1381,1850
  (road city-loc-99 city-loc-184)
  (= (road-length city-loc-99 city-loc-184) 12)
  ; 630,0 -> 587,135
  (road city-loc-185 city-loc-73)
  (= (road-length city-loc-185 city-loc-73) 15)
  ; 587,135 -> 630,0
  (road city-loc-73 city-loc-185)
  (= (road-length city-loc-73 city-loc-185) 15)
  ; 630,0 -> 511,35
  (road city-loc-185 city-loc-165)
  (= (road-length city-loc-185 city-loc-165) 13)
  ; 511,35 -> 630,0
  (road city-loc-165 city-loc-185)
  (= (road-length city-loc-165 city-loc-185) 13)
  ; 630,0 -> 770,38
  (road city-loc-185 city-loc-182)
  (= (road-length city-loc-185 city-loc-182) 15)
  ; 770,38 -> 630,0
  (road city-loc-182 city-loc-185)
  (= (road-length city-loc-182 city-loc-185) 15)
  ; 1409,434 -> 1353,561
  (road city-loc-186 city-loc-61)
  (= (road-length city-loc-186 city-loc-61) 14)
  ; 1353,561 -> 1409,434
  (road city-loc-61 city-loc-186)
  (= (road-length city-loc-61 city-loc-186) 14)
  ; 948,15 -> 902,188
  (road city-loc-187 city-loc-44)
  (= (road-length city-loc-187 city-loc-44) 18)
  ; 902,188 -> 948,15
  (road city-loc-44 city-loc-187)
  (= (road-length city-loc-44 city-loc-187) 18)
  ; 948,15 -> 770,38
  (road city-loc-187 city-loc-182)
  (= (road-length city-loc-187 city-loc-182) 18)
  ; 770,38 -> 948,15
  (road city-loc-182 city-loc-187)
  (= (road-length city-loc-182 city-loc-187) 18)
  ; 756,1734 -> 581,1773
  (road city-loc-188 city-loc-18)
  (= (road-length city-loc-188 city-loc-18) 18)
  ; 581,1773 -> 756,1734
  (road city-loc-18 city-loc-188)
  (= (road-length city-loc-18 city-loc-188) 18)
  ; 756,1734 -> 724,1878
  (road city-loc-188 city-loc-29)
  (= (road-length city-loc-188 city-loc-29) 15)
  ; 724,1878 -> 756,1734
  (road city-loc-29 city-loc-188)
  (= (road-length city-loc-29 city-loc-188) 15)
  ; 756,1734 -> 815,1834
  (road city-loc-188 city-loc-31)
  (= (road-length city-loc-188 city-loc-31) 12)
  ; 815,1834 -> 756,1734
  (road city-loc-31 city-loc-188)
  (= (road-length city-loc-31 city-loc-188) 12)
  ; 756,1734 -> 762,1552
  (road city-loc-188 city-loc-68)
  (= (road-length city-loc-188 city-loc-68) 19)
  ; 762,1552 -> 756,1734
  (road city-loc-68 city-loc-188)
  (= (road-length city-loc-68 city-loc-188) 19)
  ; 756,1734 -> 678,1607
  (road city-loc-188 city-loc-107)
  (= (road-length city-loc-188 city-loc-107) 15)
  ; 678,1607 -> 756,1734
  (road city-loc-107 city-loc-188)
  (= (road-length city-loc-107 city-loc-188) 15)
  ; 756,1734 -> 882,1624
  (road city-loc-188 city-loc-157)
  (= (road-length city-loc-188 city-loc-157) 17)
  ; 882,1624 -> 756,1734
  (road city-loc-157 city-loc-188)
  (= (road-length city-loc-157 city-loc-188) 17)
  ; 2184,97 -> 2075,19
  (road city-loc-189 city-loc-62)
  (= (road-length city-loc-189 city-loc-62) 14)
  ; 2075,19 -> 2184,97
  (road city-loc-62 city-loc-189)
  (= (road-length city-loc-62 city-loc-189) 14)
  ; 2184,97 -> 2072,180
  (road city-loc-189 city-loc-83)
  (= (road-length city-loc-189 city-loc-83) 14)
  ; 2072,180 -> 2184,97
  (road city-loc-83 city-loc-189)
  (= (road-length city-loc-83 city-loc-189) 14)
  ; 1065,2113 -> 1193,2188
  (road city-loc-190 city-loc-69)
  (= (road-length city-loc-190 city-loc-69) 15)
  ; 1193,2188 -> 1065,2113
  (road city-loc-69 city-loc-190)
  (= (road-length city-loc-69 city-loc-190) 15)
  ; 1065,2113 -> 970,2056
  (road city-loc-190 city-loc-71)
  (= (road-length city-loc-190 city-loc-71) 12)
  ; 970,2056 -> 1065,2113
  (road city-loc-71 city-loc-190)
  (= (road-length city-loc-71 city-loc-190) 12)
  ; 1065,2113 -> 950,2195
  (road city-loc-190 city-loc-135)
  (= (road-length city-loc-190 city-loc-135) 15)
  ; 950,2195 -> 1065,2113
  (road city-loc-135 city-loc-190)
  (= (road-length city-loc-135 city-loc-190) 15)
  ; 477,1960 -> 351,1916
  (road city-loc-191 city-loc-58)
  (= (road-length city-loc-191 city-loc-58) 14)
  ; 351,1916 -> 477,1960
  (road city-loc-58 city-loc-191)
  (= (road-length city-loc-58 city-loc-191) 14)
  ; 477,1960 -> 499,2063
  (road city-loc-191 city-loc-77)
  (= (road-length city-loc-191 city-loc-77) 11)
  ; 499,2063 -> 477,1960
  (road city-loc-77 city-loc-191)
  (= (road-length city-loc-77 city-loc-191) 11)
  ; 477,1960 -> 559,1898
  (road city-loc-191 city-loc-150)
  (= (road-length city-loc-191 city-loc-150) 11)
  ; 559,1898 -> 477,1960
  (road city-loc-150 city-loc-191)
  (= (road-length city-loc-150 city-loc-191) 11)
  ; 1485,358 -> 1602,500
  (road city-loc-192 city-loc-36)
  (= (road-length city-loc-192 city-loc-36) 19)
  ; 1602,500 -> 1485,358
  (road city-loc-36 city-loc-192)
  (= (road-length city-loc-36 city-loc-192) 19)
  ; 1485,358 -> 1515,202
  (road city-loc-192 city-loc-102)
  (= (road-length city-loc-192 city-loc-102) 16)
  ; 1515,202 -> 1485,358
  (road city-loc-102 city-loc-192)
  (= (road-length city-loc-102 city-loc-192) 16)
  ; 1485,358 -> 1409,434
  (road city-loc-192 city-loc-186)
  (= (road-length city-loc-192 city-loc-186) 11)
  ; 1409,434 -> 1485,358
  (road city-loc-186 city-loc-192)
  (= (road-length city-loc-186 city-loc-192) 11)
  ; 1066,993 -> 1222,1000
  (road city-loc-193 city-loc-14)
  (= (road-length city-loc-193 city-loc-14) 16)
  ; 1222,1000 -> 1066,993
  (road city-loc-14 city-loc-193)
  (= (road-length city-loc-14 city-loc-193) 16)
  ; 1066,993 -> 919,883
  (road city-loc-193 city-loc-53)
  (= (road-length city-loc-193 city-loc-53) 19)
  ; 919,883 -> 1066,993
  (road city-loc-53 city-loc-193)
  (= (road-length city-loc-53 city-loc-193) 19)
  ; 366,1305 -> 232,1280
  (road city-loc-194 city-loc-70)
  (= (road-length city-loc-194 city-loc-70) 14)
  ; 232,1280 -> 366,1305
  (road city-loc-70 city-loc-194)
  (= (road-length city-loc-70 city-loc-194) 14)
  ; 366,1305 -> 395,1196
  (road city-loc-194 city-loc-75)
  (= (road-length city-loc-194 city-loc-75) 12)
  ; 395,1196 -> 366,1305
  (road city-loc-75 city-loc-194)
  (= (road-length city-loc-75 city-loc-194) 12)
  ; 366,1305 -> 256,1395
  (road city-loc-194 city-loc-78)
  (= (road-length city-loc-194 city-loc-78) 15)
  ; 256,1395 -> 366,1305
  (road city-loc-78 city-loc-194)
  (= (road-length city-loc-78 city-loc-194) 15)
  ; 366,1305 -> 479,1314
  (road city-loc-194 city-loc-106)
  (= (road-length city-loc-194 city-loc-106) 12)
  ; 479,1314 -> 366,1305
  (road city-loc-106 city-loc-194)
  (= (road-length city-loc-106 city-loc-194) 12)
  ; 629,537 -> 581,445
  (road city-loc-195 city-loc-13)
  (= (road-length city-loc-195 city-loc-13) 11)
  ; 581,445 -> 629,537
  (road city-loc-13 city-loc-195)
  (= (road-length city-loc-13 city-loc-195) 11)
  ; 629,537 -> 662,654
  (road city-loc-195 city-loc-37)
  (= (road-length city-loc-195 city-loc-37) 13)
  ; 662,654 -> 629,537
  (road city-loc-37 city-loc-195)
  (= (road-length city-loc-37 city-loc-195) 13)
  ; 629,537 -> 781,520
  (road city-loc-195 city-loc-167)
  (= (road-length city-loc-195 city-loc-167) 16)
  ; 781,520 -> 629,537
  (road city-loc-167 city-loc-195)
  (= (road-length city-loc-167 city-loc-195) 16)
  ; 1967,1979 -> 1845,2004
  (road city-loc-196 city-loc-23)
  (= (road-length city-loc-196 city-loc-23) 13)
  ; 1845,2004 -> 1967,1979
  (road city-loc-23 city-loc-196)
  (= (road-length city-loc-23 city-loc-196) 13)
  ; 1967,1979 -> 1971,2134
  (road city-loc-196 city-loc-25)
  (= (road-length city-loc-196 city-loc-25) 16)
  ; 1971,2134 -> 1967,1979
  (road city-loc-25 city-loc-196)
  (= (road-length city-loc-25 city-loc-196) 16)
  ; 1967,1979 -> 2110,2013
  (road city-loc-196 city-loc-64)
  (= (road-length city-loc-196 city-loc-64) 15)
  ; 2110,2013 -> 1967,1979
  (road city-loc-64 city-loc-196)
  (= (road-length city-loc-64 city-loc-196) 15)
  ; 1967,1979 -> 1874,1854
  (road city-loc-196 city-loc-161)
  (= (road-length city-loc-196 city-loc-161) 16)
  ; 1874,1854 -> 1967,1979
  (road city-loc-161 city-loc-196)
  (= (road-length city-loc-161 city-loc-196) 16)
  ; 114,2173 -> 214,2187
  (road city-loc-197 city-loc-4)
  (= (road-length city-loc-197 city-loc-4) 11)
  ; 214,2187 -> 114,2173
  (road city-loc-4 city-loc-197)
  (= (road-length city-loc-4 city-loc-197) 11)
  ; 114,2173 -> 189,2089
  (road city-loc-197 city-loc-17)
  (= (road-length city-loc-197 city-loc-17) 12)
  ; 189,2089 -> 114,2173
  (road city-loc-17 city-loc-197)
  (= (road-length city-loc-17 city-loc-197) 12)
  ; 114,2173 -> 100,2036
  (road city-loc-197 city-loc-85)
  (= (road-length city-loc-197 city-loc-85) 14)
  ; 100,2036 -> 114,2173
  (road city-loc-85 city-loc-197)
  (= (road-length city-loc-85 city-loc-197) 14)
  ; 799,2036 -> 724,1878
  (road city-loc-198 city-loc-29)
  (= (road-length city-loc-198 city-loc-29) 18)
  ; 724,1878 -> 799,2036
  (road city-loc-29 city-loc-198)
  (= (road-length city-loc-29 city-loc-198) 18)
  ; 799,2036 -> 970,2056
  (road city-loc-198 city-loc-71)
  (= (road-length city-loc-198 city-loc-71) 18)
  ; 970,2056 -> 799,2036
  (road city-loc-71 city-loc-198)
  (= (road-length city-loc-71 city-loc-198) 18)
  ; 799,2036 -> 624,2086
  (road city-loc-198 city-loc-127)
  (= (road-length city-loc-198 city-loc-127) 19)
  ; 624,2086 -> 799,2036
  (road city-loc-127 city-loc-198)
  (= (road-length city-loc-127 city-loc-198) 19)
  ; 1149,1891 -> 1227,1990
  (road city-loc-199 city-loc-34)
  (= (road-length city-loc-199 city-loc-34) 13)
  ; 1227,1990 -> 1149,1891
  (road city-loc-34 city-loc-199)
  (= (road-length city-loc-34 city-loc-199) 13)
  ; 1149,1891 -> 1195,1726
  (road city-loc-199 city-loc-79)
  (= (road-length city-loc-199 city-loc-79) 18)
  ; 1195,1726 -> 1149,1891
  (road city-loc-79 city-loc-199)
  (= (road-length city-loc-79 city-loc-199) 18)
  ; 1149,1891 -> 1044,1914
  (road city-loc-199 city-loc-179)
  (= (road-length city-loc-199 city-loc-179) 11)
  ; 1044,1914 -> 1149,1891
  (road city-loc-179 city-loc-199)
  (= (road-length city-loc-179 city-loc-199) 11)
  ; 1980,1485 -> 1905,1622
  (road city-loc-200 city-loc-66)
  (= (road-length city-loc-200 city-loc-66) 16)
  ; 1905,1622 -> 1980,1485
  (road city-loc-66 city-loc-200)
  (= (road-length city-loc-66 city-loc-200) 16)
  ; 1980,1485 -> 2085,1468
  (road city-loc-200 city-loc-121)
  (= (road-length city-loc-200 city-loc-121) 11)
  ; 2085,1468 -> 1980,1485
  (road city-loc-121 city-loc-200)
  (= (road-length city-loc-121 city-loc-200) 11)
  ; 1980,1485 -> 1856,1457
  (road city-loc-200 city-loc-149)
  (= (road-length city-loc-200 city-loc-149) 13)
  ; 1856,1457 -> 1980,1485
  (road city-loc-149 city-loc-200)
  (= (road-length city-loc-149 city-loc-200) 13)
  ; 429,931 -> 300,991
  (road city-loc-201 city-loc-89)
  (= (road-length city-loc-201 city-loc-89) 15)
  ; 300,991 -> 429,931
  (road city-loc-89 city-loc-201)
  (= (road-length city-loc-89 city-loc-201) 15)
  ; 429,931 -> 451,819
  (road city-loc-201 city-loc-125)
  (= (road-length city-loc-201 city-loc-125) 12)
  ; 451,819 -> 429,931
  (road city-loc-125 city-loc-201)
  (= (road-length city-loc-125 city-loc-201) 12)
  ; 429,931 -> 268,862
  (road city-loc-201 city-loc-174)
  (= (road-length city-loc-201 city-loc-174) 18)
  ; 268,862 -> 429,931
  (road city-loc-174 city-loc-201)
  (= (road-length city-loc-174 city-loc-201) 18)
  ; 1199,1133 -> 1222,1000
  (road city-loc-202 city-loc-14)
  (= (road-length city-loc-202 city-loc-14) 14)
  ; 1222,1000 -> 1199,1133
  (road city-loc-14 city-loc-202)
  (= (road-length city-loc-14 city-loc-202) 14)
  ; 1199,1133 -> 1126,1266
  (road city-loc-202 city-loc-72)
  (= (road-length city-loc-202 city-loc-72) 16)
  ; 1126,1266 -> 1199,1133
  (road city-loc-72 city-loc-202)
  (= (road-length city-loc-72 city-loc-202) 16)
  ; 1199,1133 -> 1336,1225
  (road city-loc-202 city-loc-103)
  (= (road-length city-loc-202 city-loc-103) 17)
  ; 1336,1225 -> 1199,1133
  (road city-loc-103 city-loc-202)
  (= (road-length city-loc-103 city-loc-202) 17)
  ; 641,361 -> 581,445
  (road city-loc-203 city-loc-13)
  (= (road-length city-loc-203 city-loc-13) 11)
  ; 581,445 -> 641,361
  (road city-loc-13 city-loc-203)
  (= (road-length city-loc-13 city-loc-203) 11)
  ; 641,361 -> 810,310
  (road city-loc-203 city-loc-112)
  (= (road-length city-loc-203 city-loc-112) 18)
  ; 810,310 -> 641,361
  (road city-loc-112 city-loc-203)
  (= (road-length city-loc-112 city-loc-203) 18)
  ; 641,361 -> 629,537
  (road city-loc-203 city-loc-195)
  (= (road-length city-loc-203 city-loc-195) 18)
  ; 629,537 -> 641,361
  (road city-loc-195 city-loc-203)
  (= (road-length city-loc-195 city-loc-203) 18)
  ; 1310,7 -> 1446,121
  (road city-loc-204 city-loc-27)
  (= (road-length city-loc-204 city-loc-27) 18)
  ; 1446,121 -> 1310,7
  (road city-loc-27 city-loc-204)
  (= (road-length city-loc-27 city-loc-204) 18)
  ; 1310,7 -> 1473,23
  (road city-loc-204 city-loc-91)
  (= (road-length city-loc-204 city-loc-91) 17)
  ; 1473,23 -> 1310,7
  (road city-loc-91 city-loc-204)
  (= (road-length city-loc-91 city-loc-204) 17)
  ; 1310,7 -> 1330,109
  (road city-loc-204 city-loc-177)
  (= (road-length city-loc-204 city-loc-177) 11)
  ; 1330,109 -> 1310,7
  (road city-loc-177 city-loc-204)
  (= (road-length city-loc-177 city-loc-204) 11)
  ; 1729,2086 -> 1845,2004
  (road city-loc-205 city-loc-23)
  (= (road-length city-loc-205 city-loc-23) 15)
  ; 1845,2004 -> 1729,2086
  (road city-loc-23 city-loc-205)
  (= (road-length city-loc-23 city-loc-205) 15)
  ; 1729,2086 -> 1621,2060
  (road city-loc-205 city-loc-55)
  (= (road-length city-loc-205 city-loc-55) 12)
  ; 1621,2060 -> 1729,2086
  (road city-loc-55 city-loc-205)
  (= (road-length city-loc-55 city-loc-205) 12)
  ; 1729,2086 -> 1794,2238
  (road city-loc-205 city-loc-113)
  (= (road-length city-loc-205 city-loc-113) 17)
  ; 1794,2238 -> 1729,2086
  (road city-loc-113 city-loc-205)
  (= (road-length city-loc-113 city-loc-205) 17)
  ; 1729,2086 -> 1701,2194
  (road city-loc-205 city-loc-133)
  (= (road-length city-loc-205 city-loc-133) 12)
  ; 1701,2194 -> 1729,2086
  (road city-loc-133 city-loc-205)
  (= (road-length city-loc-133 city-loc-205) 12)
  ; 2249,1328 -> 2191,1448
  (road city-loc-206 city-loc-84)
  (= (road-length city-loc-206 city-loc-84) 14)
  ; 2191,1448 -> 2249,1328
  (road city-loc-84 city-loc-206)
  (= (road-length city-loc-84 city-loc-206) 14)
  ; 1000,1534 -> 1141,1437
  (road city-loc-207 city-loc-15)
  (= (road-length city-loc-207 city-loc-15) 18)
  ; 1141,1437 -> 1000,1534
  (road city-loc-15 city-loc-207)
  (= (road-length city-loc-15 city-loc-207) 18)
  ; 1000,1534 -> 1031,1379
  (road city-loc-207 city-loc-42)
  (= (road-length city-loc-207 city-loc-42) 16)
  ; 1031,1379 -> 1000,1534
  (road city-loc-42 city-loc-207)
  (= (road-length city-loc-42 city-loc-207) 16)
  ; 1000,1534 -> 1161,1567
  (road city-loc-207 city-loc-81)
  (= (road-length city-loc-207 city-loc-81) 17)
  ; 1161,1567 -> 1000,1534
  (road city-loc-81 city-loc-207)
  (= (road-length city-loc-81 city-loc-207) 17)
  ; 1000,1534 -> 899,1415
  (road city-loc-207 city-loc-124)
  (= (road-length city-loc-207 city-loc-124) 16)
  ; 899,1415 -> 1000,1534
  (road city-loc-124 city-loc-207)
  (= (road-length city-loc-124 city-loc-207) 16)
  ; 1000,1534 -> 882,1624
  (road city-loc-207 city-loc-157)
  (= (road-length city-loc-207 city-loc-157) 15)
  ; 882,1624 -> 1000,1534
  (road city-loc-157 city-loc-207)
  (= (road-length city-loc-157 city-loc-207) 15)
  ; 377,474 -> 217,545
  (road city-loc-208 city-loc-129)
  (= (road-length city-loc-208 city-loc-129) 18)
  ; 217,545 -> 377,474
  (road city-loc-129 city-loc-208)
  (= (road-length city-loc-129 city-loc-208) 18)
  ; 377,474 -> 391,371
  (road city-loc-208 city-loc-145)
  (= (road-length city-loc-208 city-loc-145) 11)
  ; 391,371 -> 377,474
  (road city-loc-145 city-loc-208)
  (= (road-length city-loc-145 city-loc-208) 11)
  ; 377,474 -> 423,635
  (road city-loc-208 city-loc-168)
  (= (road-length city-loc-208 city-loc-168) 17)
  ; 423,635 -> 377,474
  (road city-loc-168 city-loc-208)
  (= (road-length city-loc-168 city-loc-208) 17)
  ; 1473,626 -> 1602,500
  (road city-loc-209 city-loc-36)
  (= (road-length city-loc-209 city-loc-36) 18)
  ; 1602,500 -> 1473,626
  (road city-loc-36 city-loc-209)
  (= (road-length city-loc-36 city-loc-209) 18)
  ; 1473,626 -> 1353,561
  (road city-loc-209 city-loc-61)
  (= (road-length city-loc-209 city-loc-61) 14)
  ; 1353,561 -> 1473,626
  (road city-loc-61 city-loc-209)
  (= (road-length city-loc-61 city-loc-209) 14)
  ; 1473,626 -> 1519,724
  (road city-loc-209 city-loc-108)
  (= (road-length city-loc-209 city-loc-108) 11)
  ; 1519,724 -> 1473,626
  (road city-loc-108 city-loc-209)
  (= (road-length city-loc-108 city-loc-209) 11)
  ; 1473,626 -> 1344,681
  (road city-loc-209 city-loc-114)
  (= (road-length city-loc-209 city-loc-114) 14)
  ; 1344,681 -> 1473,626
  (road city-loc-114 city-loc-209)
  (= (road-length city-loc-114 city-loc-209) 14)
  ; 2193,1817 -> 2223,1925
  (road city-loc-210 city-loc-138)
  (= (road-length city-loc-210 city-loc-138) 12)
  ; 2223,1925 -> 2193,1817
  (road city-loc-138 city-loc-210)
  (= (road-length city-loc-138 city-loc-210) 12)
  ; 1642,384 -> 1602,500
  (road city-loc-211 city-loc-36)
  (= (road-length city-loc-211 city-loc-36) 13)
  ; 1602,500 -> 1642,384
  (road city-loc-36 city-loc-211)
  (= (road-length city-loc-36 city-loc-211) 13)
  ; 1642,384 -> 1700,292
  (road city-loc-211 city-loc-43)
  (= (road-length city-loc-211 city-loc-43) 11)
  ; 1700,292 -> 1642,384
  (road city-loc-43 city-loc-211)
  (= (road-length city-loc-43 city-loc-211) 11)
  ; 1642,384 -> 1485,358
  (road city-loc-211 city-loc-192)
  (= (road-length city-loc-211 city-loc-192) 16)
  ; 1485,358 -> 1642,384
  (road city-loc-192 city-loc-211)
  (= (road-length city-loc-192 city-loc-211) 16)
  ; 636,1504 -> 634,1325
  (road city-loc-212 city-loc-49)
  (= (road-length city-loc-212 city-loc-49) 18)
  ; 634,1325 -> 636,1504
  (road city-loc-49 city-loc-212)
  (= (road-length city-loc-49 city-loc-212) 18)
  ; 636,1504 -> 762,1552
  (road city-loc-212 city-loc-68)
  (= (road-length city-loc-212 city-loc-68) 14)
  ; 762,1552 -> 636,1504
  (road city-loc-68 city-loc-212)
  (= (road-length city-loc-68 city-loc-212) 14)
  ; 636,1504 -> 678,1607
  (road city-loc-212 city-loc-107)
  (= (road-length city-loc-212 city-loc-107) 12)
  ; 678,1607 -> 636,1504
  (road city-loc-107 city-loc-212)
  (= (road-length city-loc-107 city-loc-212) 12)
  ; 636,1504 -> 469,1494
  (road city-loc-212 city-loc-115)
  (= (road-length city-loc-212 city-loc-115) 17)
  ; 469,1494 -> 636,1504
  (road city-loc-115 city-loc-212)
  (= (road-length city-loc-115 city-loc-212) 17)
  ; 1140,925 -> 1222,1000
  (road city-loc-213 city-loc-14)
  (= (road-length city-loc-213 city-loc-14) 12)
  ; 1222,1000 -> 1140,925
  (road city-loc-14 city-loc-213)
  (= (road-length city-loc-14 city-loc-213) 12)
  ; 1140,925 -> 1235,785
  (road city-loc-213 city-loc-48)
  (= (road-length city-loc-213 city-loc-48) 17)
  ; 1235,785 -> 1140,925
  (road city-loc-48 city-loc-213)
  (= (road-length city-loc-48 city-loc-213) 17)
  ; 1140,925 -> 1020,798
  (road city-loc-213 city-loc-163)
  (= (road-length city-loc-213 city-loc-163) 18)
  ; 1020,798 -> 1140,925
  (road city-loc-163 city-loc-213)
  (= (road-length city-loc-163 city-loc-213) 18)
  ; 1140,925 -> 1238,898
  (road city-loc-213 city-loc-169)
  (= (road-length city-loc-213 city-loc-169) 11)
  ; 1238,898 -> 1140,925
  (road city-loc-169 city-loc-213)
  (= (road-length city-loc-169 city-loc-213) 11)
  ; 1140,925 -> 1066,993
  (road city-loc-213 city-loc-193)
  (= (road-length city-loc-213 city-loc-193) 10)
  ; 1066,993 -> 1140,925
  (road city-loc-193 city-loc-213)
  (= (road-length city-loc-193 city-loc-213) 10)
  ; 2211,444 -> 2110,311
  (road city-loc-214 city-loc-7)
  (= (road-length city-loc-214 city-loc-7) 17)
  ; 2110,311 -> 2211,444
  (road city-loc-7 city-loc-214)
  (= (road-length city-loc-7 city-loc-214) 17)
  ; 2211,444 -> 2100,426
  (road city-loc-214 city-loc-28)
  (= (road-length city-loc-214 city-loc-28) 12)
  ; 2100,426 -> 2211,444
  (road city-loc-28 city-loc-214)
  (= (road-length city-loc-28 city-loc-214) 12)
  ; 2211,444 -> 2122,591
  (road city-loc-214 city-loc-110)
  (= (road-length city-loc-214 city-loc-110) 18)
  ; 2122,591 -> 2211,444
  (road city-loc-110 city-loc-214)
  (= (road-length city-loc-110 city-loc-214) 18)
  ; 2232,1028 -> 2141,1082
  (road city-loc-215 city-loc-16)
  (= (road-length city-loc-215 city-loc-16) 11)
  ; 2141,1082 -> 2232,1028
  (road city-loc-16 city-loc-215)
  (= (road-length city-loc-16 city-loc-215) 11)
  ; 2232,1028 -> 2133,932
  (road city-loc-215 city-loc-20)
  (= (road-length city-loc-215 city-loc-20) 14)
  ; 2133,932 -> 2232,1028
  (road city-loc-20 city-loc-215)
  (= (road-length city-loc-20 city-loc-215) 14)
  ; 307,1131 -> 232,1280
  (road city-loc-216 city-loc-70)
  (= (road-length city-loc-216 city-loc-70) 17)
  ; 232,1280 -> 307,1131
  (road city-loc-70 city-loc-216)
  (= (road-length city-loc-70 city-loc-216) 17)
  ; 307,1131 -> 395,1196
  (road city-loc-216 city-loc-75)
  (= (road-length city-loc-216 city-loc-75) 11)
  ; 395,1196 -> 307,1131
  (road city-loc-75 city-loc-216)
  (= (road-length city-loc-75 city-loc-216) 11)
  ; 307,1131 -> 300,991
  (road city-loc-216 city-loc-89)
  (= (road-length city-loc-216 city-loc-89) 14)
  ; 300,991 -> 307,1131
  (road city-loc-89 city-loc-216)
  (= (road-length city-loc-89 city-loc-216) 14)
  ; 307,1131 -> 366,1305
  (road city-loc-216 city-loc-194)
  (= (road-length city-loc-216 city-loc-194) 19)
  ; 366,1305 -> 307,1131
  (road city-loc-194 city-loc-216)
  (= (road-length city-loc-194 city-loc-216) 19)
  ; 684,2242 -> 624,2086
  (road city-loc-217 city-loc-127)
  (= (road-length city-loc-217 city-loc-127) 17)
  ; 624,2086 -> 684,2242
  (road city-loc-127 city-loc-217)
  (= (road-length city-loc-127 city-loc-217) 17)
  (at package-1 city-loc-34)
  (at package-2 city-loc-97)
  (at package-3 city-loc-23)
  (at package-4 city-loc-208)
  (at package-5 city-loc-66)
  (at package-6 city-loc-167)
  (at package-7 city-loc-2)
  (at package-8 city-loc-6)
  (at package-9 city-loc-74)
  (at package-10 city-loc-94)
  (at package-11 city-loc-55)
  (at package-12 city-loc-137)
  (at package-13 city-loc-52)
  (at package-14 city-loc-56)
  (at package-15 city-loc-148)
  (at package-16 city-loc-89)
  (at package-17 city-loc-149)
  (at package-18 city-loc-25)
  (at package-19 city-loc-22)
  (at package-20 city-loc-38)
  (at package-21 city-loc-151)
  (at package-22 city-loc-113)
  (at package-23 city-loc-82)
  (at package-24 city-loc-122)
  (at package-25 city-loc-57)
  (at package-26 city-loc-200)
  (at package-27 city-loc-133)
  (at package-28 city-loc-70)
  (at package-29 city-loc-128)
  (at package-30 city-loc-47)
  (at package-31 city-loc-16)
  (at package-32 city-loc-98)
  (at package-33 city-loc-105)
  (at package-34 city-loc-164)
  (at package-35 city-loc-207)
  (at package-36 city-loc-209)
  (at package-37 city-loc-4)
  (at package-38 city-loc-135)
  (at package-39 city-loc-9)
  (at package-40 city-loc-75)
  (at package-41 city-loc-149)
  (at package-42 city-loc-98)
  (at package-43 city-loc-171)
  (at package-44 city-loc-197)
  (at package-45 city-loc-110)
  (at package-46 city-loc-170)
  (at package-47 city-loc-161)
  (at package-48 city-loc-121)
  (at package-49 city-loc-108)
  (at package-50 city-loc-168)
  (at package-51 city-loc-139)
  (at package-52 city-loc-201)
  (at package-53 city-loc-79)
  (at package-54 city-loc-52)
  (at package-55 city-loc-202)
  (at package-56 city-loc-152)
  (at package-57 city-loc-156)
  (at package-58 city-loc-63)
  (at package-59 city-loc-16)
  (at package-60 city-loc-97)
  (at package-61 city-loc-150)
  (at package-62 city-loc-144)
  (at package-63 city-loc-42)
  (at package-64 city-loc-212)
  (at package-65 city-loc-162)
  (at package-66 city-loc-92)
  (at package-67 city-loc-45)
  (at package-68 city-loc-35)
  (at package-69 city-loc-173)
  (at package-70 city-loc-38)
  (at package-71 city-loc-139)
  (at package-72 city-loc-62)
  (at package-73 city-loc-176)
  (at package-74 city-loc-6)
  (at package-75 city-loc-136)
  (at package-76 city-loc-102)
  (at package-77 city-loc-190)
  (at package-78 city-loc-61)
  (at package-79 city-loc-117)
  (at package-80 city-loc-203)
  (at package-81 city-loc-109)
  (at package-82 city-loc-178)
  (at package-83 city-loc-65)
  (at package-84 city-loc-4)
  (at package-85 city-loc-15)
  (at package-86 city-loc-26)
  (at package-87 city-loc-105)
  (at package-88 city-loc-81)
  (at package-89 city-loc-50)
  (at package-90 city-loc-137)
  (at package-91 city-loc-192)
  (at package-92 city-loc-9)
  (at package-93 city-loc-12)
  (at package-94 city-loc-120)
  (at package-95 city-loc-123)
  (at package-96 city-loc-51)
  (at package-97 city-loc-92)
  (at package-98 city-loc-119)
  (at package-99 city-loc-133)
  (at package-100 city-loc-136)
  (at package-101 city-loc-214)
  (at package-102 city-loc-166)
  (at package-103 city-loc-17)
  (at package-104 city-loc-151)
  (at package-105 city-loc-159)
  (at package-106 city-loc-69)
  (at package-107 city-loc-189)
  (at package-108 city-loc-103)
  (at package-109 city-loc-134)
  (at package-110 city-loc-15)
  (at package-111 city-loc-21)
  (at package-112 city-loc-44)
  (at package-113 city-loc-195)
  (at package-114 city-loc-105)
  (at package-115 city-loc-94)
  (at package-116 city-loc-72)
  (at package-117 city-loc-154)
  (at package-118 city-loc-103)
  (at package-119 city-loc-130)
  (at package-120 city-loc-88)
  (at package-121 city-loc-111)
  (at package-122 city-loc-99)
  (at package-123 city-loc-128)
  (at package-124 city-loc-80)
  (at package-125 city-loc-63)
  (at package-126 city-loc-125)
  (at package-127 city-loc-176)
  (at package-128 city-loc-41)
  (at package-129 city-loc-202)
  (at package-130 city-loc-73)
  (at package-131 city-loc-95)
  (at package-132 city-loc-178)
  (at package-133 city-loc-139)
  (at package-134 city-loc-175)
  (at package-135 city-loc-178)
  (at package-136 city-loc-66)
  (at package-137 city-loc-59)
  (at package-138 city-loc-199)
  (at package-139 city-loc-58)
  (at package-140 city-loc-116)
  (at package-141 city-loc-120)
  (at package-142 city-loc-75)
  (at package-143 city-loc-17)
  (at package-144 city-loc-54)
  (at package-145 city-loc-95)
  (at package-146 city-loc-126)
  (at package-147 city-loc-30)
  (at package-148 city-loc-175)
  (at package-149 city-loc-71)
  (at package-150 city-loc-89)
  (at package-151 city-loc-48)
  (at package-152 city-loc-190)
  (at package-153 city-loc-145)
  (at package-154 city-loc-110)
  (at package-155 city-loc-173)
  (at package-156 city-loc-190)
  (at package-157 city-loc-156)
  (at package-158 city-loc-198)
  (at package-159 city-loc-146)
  (at package-160 city-loc-16)
  (at package-161 city-loc-112)
  (at package-162 city-loc-12)
  (at package-163 city-loc-173)
  (at package-164 city-loc-153)
  (at package-165 city-loc-32)
  (at package-166 city-loc-85)
  (at package-167 city-loc-5)
  (at package-168 city-loc-5)
  (at package-169 city-loc-30)
  (at package-170 city-loc-216)
  (at package-171 city-loc-49)
  (at package-172 city-loc-190)
  (at package-173 city-loc-217)
  (at package-174 city-loc-100)
  (at package-175 city-loc-177)
  (at package-176 city-loc-124)
  (at package-177 city-loc-51)
  (at package-178 city-loc-152)
  (at package-179 city-loc-212)
  (at package-180 city-loc-190)
  (at package-181 city-loc-129)
  (at package-182 city-loc-160)
  (at package-183 city-loc-180)
  (at package-184 city-loc-104)
  (at package-185 city-loc-180)
  (at package-186 city-loc-65)
  (at package-187 city-loc-131)
  (at package-188 city-loc-29)
  (at package-189 city-loc-121)
  (at package-190 city-loc-185)
  (at package-191 city-loc-196)
  (at package-192 city-loc-48)
  (at package-193 city-loc-143)
  (at package-194 city-loc-25)
  (at package-195 city-loc-95)
  (at package-196 city-loc-27)
  (at package-197 city-loc-68)
  (at package-198 city-loc-182)
  (at package-199 city-loc-162)
  (at package-200 city-loc-206)
  (at package-201 city-loc-214)
  (at package-202 city-loc-196)
  (at package-203 city-loc-155)
  (at package-204 city-loc-156)
  (at package-205 city-loc-153)
  (at package-206 city-loc-38)
  (at package-207 city-loc-179)
  (at package-208 city-loc-85)
  (at package-209 city-loc-165)
  (at package-210 city-loc-193)
  (at package-211 city-loc-90)
  (at package-212 city-loc-191)
  (at package-213 city-loc-72)
  (at package-214 city-loc-73)
  (at package-215 city-loc-21)
  (at package-216 city-loc-106)
  (at package-217 city-loc-81)
  (at truck-1 city-loc-212)
  (capacity truck-1 capacity-3)
  (at truck-2 city-loc-112)
  (capacity truck-2 capacity-3)
  (at truck-3 city-loc-189)
  (capacity truck-3 capacity-3)
  (at truck-4 city-loc-92)
  (capacity truck-4 capacity-4)
  (at truck-5 city-loc-142)
  (capacity truck-5 capacity-4)
  (at truck-6 city-loc-140)
  (capacity truck-6 capacity-4)
  (at truck-7 city-loc-53)
  (capacity truck-7 capacity-2)
  (at truck-8 city-loc-123)
  (capacity truck-8 capacity-3)
  (at truck-9 city-loc-190)
  (capacity truck-9 capacity-3)
  (at truck-10 city-loc-159)
  (capacity truck-10 capacity-4)
  (at truck-11 city-loc-2)
  (capacity truck-11 capacity-2)
  (at truck-12 city-loc-81)
  (capacity truck-12 capacity-3)
 )
 (:goal (and
  (at package-1 city-loc-179)
  (at package-2 city-loc-66)
  (at package-3 city-loc-202)
  (at package-4 city-loc-79)
  (at package-5 city-loc-65)
  (at package-6 city-loc-18)
  (at package-7 city-loc-26)
  (at package-8 city-loc-47)
  (at package-9 city-loc-57)
  (at package-10 city-loc-114)
  (at package-11 city-loc-105)
  (at package-12 city-loc-164)
  (at package-13 city-loc-19)
  (at package-14 city-loc-104)
  (at package-15 city-loc-86)
  (at package-16 city-loc-134)
  (at package-17 city-loc-189)
  (at package-18 city-loc-55)
  (at package-19 city-loc-184)
  (at package-20 city-loc-15)
  (at package-21 city-loc-41)
  (at package-22 city-loc-173)
  (at package-23 city-loc-21)
  (at package-24 city-loc-40)
  (at package-25 city-loc-28)
  (at package-26 city-loc-187)
  (at package-27 city-loc-64)
  (at package-28 city-loc-154)
  (at package-29 city-loc-13)
  (at package-30 city-loc-183)
  (at package-31 city-loc-39)
  (at package-32 city-loc-4)
  (at package-33 city-loc-139)
  (at package-34 city-loc-88)
  (at package-35 city-loc-120)
  (at package-36 city-loc-4)
  (at package-37 city-loc-9)
  (at package-38 city-loc-57)
  (at package-39 city-loc-171)
  (at package-40 city-loc-183)
  (at package-41 city-loc-48)
  (at package-42 city-loc-129)
  (at package-43 city-loc-192)
  (at package-44 city-loc-191)
  (at package-45 city-loc-97)
  (at package-46 city-loc-109)
  (at package-47 city-loc-179)
  (at package-48 city-loc-99)
  (at package-49 city-loc-88)
  (at package-50 city-loc-149)
  (at package-51 city-loc-30)
  (at package-52 city-loc-110)
  (at package-53 city-loc-103)
  (at package-54 city-loc-13)
  (at package-55 city-loc-205)
  (at package-56 city-loc-168)
  (at package-57 city-loc-73)
  (at package-58 city-loc-77)
  (at package-59 city-loc-175)
  (at package-60 city-loc-60)
  (at package-61 city-loc-213)
  (at package-62 city-loc-125)
  (at package-63 city-loc-98)
  (at package-64 city-loc-91)
  (at package-65 city-loc-173)
  (at package-66 city-loc-83)
  (at package-67 city-loc-113)
  (at package-68 city-loc-98)
  (at package-69 city-loc-98)
  (at package-70 city-loc-37)
  (at package-71 city-loc-196)
  (at package-72 city-loc-177)
  (at package-73 city-loc-23)
  (at package-74 city-loc-189)
  (at package-75 city-loc-171)
  (at package-76 city-loc-20)
  (at package-77 city-loc-86)
  (at package-78 city-loc-192)
  (at package-79 city-loc-123)
  (at package-80 city-loc-32)
  (at package-81 city-loc-68)
  (at package-82 city-loc-189)
  (at package-83 city-loc-168)
  (at package-84 city-loc-161)
  (at package-85 city-loc-2)
  (at package-86 city-loc-139)
  (at package-87 city-loc-193)
  (at package-88 city-loc-75)
  (at package-89 city-loc-139)
  (at package-90 city-loc-127)
  (at package-91 city-loc-34)
  (at package-92 city-loc-155)
  (at package-93 city-loc-113)
  (at package-94 city-loc-75)
  (at package-95 city-loc-101)
  (at package-96 city-loc-107)
  (at package-97 city-loc-16)
  (at package-98 city-loc-141)
  (at package-99 city-loc-148)
  (at package-100 city-loc-26)
  (at package-101 city-loc-134)
  (at package-102 city-loc-50)
  (at package-103 city-loc-26)
  (at package-104 city-loc-103)
  (at package-105 city-loc-69)
  (at package-106 city-loc-24)
  (at package-107 city-loc-131)
  (at package-108 city-loc-108)
  (at package-109 city-loc-94)
  (at package-110 city-loc-64)
  (at package-111 city-loc-123)
  (at package-112 city-loc-189)
  (at package-113 city-loc-26)
  (at package-114 city-loc-22)
  (at package-115 city-loc-67)
  (at package-116 city-loc-160)
  (at package-117 city-loc-39)
  (at package-118 city-loc-206)
  (at package-119 city-loc-186)
  (at package-120 city-loc-130)
  (at package-121 city-loc-73)
  (at package-122 city-loc-214)
  (at package-123 city-loc-66)
  (at package-124 city-loc-7)
  (at package-125 city-loc-186)
  (at package-126 city-loc-97)
  (at package-127 city-loc-95)
  (at package-128 city-loc-200)
  (at package-129 city-loc-114)
  (at package-130 city-loc-113)
  (at package-131 city-loc-98)
  (at package-132 city-loc-160)
  (at package-133 city-loc-133)
  (at package-134 city-loc-142)
  (at package-135 city-loc-86)
  (at package-136 city-loc-67)
  (at package-137 city-loc-205)
  (at package-138 city-loc-1)
  (at package-139 city-loc-213)
  (at package-140 city-loc-73)
  (at package-141 city-loc-74)
  (at package-142 city-loc-119)
  (at package-143 city-loc-42)
  (at package-144 city-loc-78)
  (at package-145 city-loc-192)
  (at package-146 city-loc-187)
  (at package-147 city-loc-92)
  (at package-148 city-loc-129)
  (at package-149 city-loc-131)
  (at package-150 city-loc-210)
  (at package-151 city-loc-117)
  (at package-152 city-loc-53)
  (at package-153 city-loc-180)
  (at package-154 city-loc-137)
  (at package-155 city-loc-3)
  (at package-156 city-loc-159)
  (at package-157 city-loc-78)
  (at package-158 city-loc-173)
  (at package-159 city-loc-102)
  (at package-160 city-loc-204)
  (at package-161 city-loc-44)
  (at package-162 city-loc-28)
  (at package-163 city-loc-93)
  (at package-164 city-loc-92)
  (at package-165 city-loc-183)
  (at package-166 city-loc-111)
  (at package-167 city-loc-128)
  (at package-168 city-loc-176)
  (at package-169 city-loc-33)
  (at package-170 city-loc-82)
  (at package-171 city-loc-31)
  (at package-172 city-loc-37)
  (at package-173 city-loc-101)
  (at package-174 city-loc-192)
  (at package-175 city-loc-139)
  (at package-176 city-loc-101)
  (at package-177 city-loc-178)
  (at package-178 city-loc-96)
  (at package-179 city-loc-39)
  (at package-180 city-loc-213)
  (at package-181 city-loc-126)
  (at package-182 city-loc-135)
  (at package-183 city-loc-11)
  (at package-184 city-loc-42)
  (at package-185 city-loc-122)
  (at package-186 city-loc-192)
  (at package-187 city-loc-130)
  (at package-188 city-loc-33)
  (at package-189 city-loc-99)
  (at package-190 city-loc-214)
  (at package-191 city-loc-200)
  (at package-192 city-loc-204)
  (at package-193 city-loc-174)
  (at package-194 city-loc-215)
  (at package-195 city-loc-195)
  (at package-196 city-loc-204)
  (at package-197 city-loc-205)
  (at package-198 city-loc-198)
  (at package-199 city-loc-194)
  (at package-200 city-loc-10)
  (at package-201 city-loc-93)
  (at package-202 city-loc-84)
  (at package-203 city-loc-15)
  (at package-204 city-loc-2)
  (at package-205 city-loc-124)
  (at package-206 city-loc-138)
  (at package-207 city-loc-52)
  (at package-208 city-loc-182)
  (at package-209 city-loc-1)
  (at package-210 city-loc-39)
  (at package-211 city-loc-58)
  (at package-212 city-loc-109)
  (at package-213 city-loc-207)
  (at package-214 city-loc-20)
  (at package-215 city-loc-80)
  (at package-216 city-loc-177)
  (at package-217 city-loc-65)
 ))
 (:metric minimize (total-cost))
)
