; Transport city-sequential-269nodes-1000size-3degree-100mindistance-15trucks-269packages-6seed

(define (problem transport-city-sequential-269nodes-1000size-3degree-100mindistance-15trucks-269packages-6seed)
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
  city-loc-218 - location
  city-loc-219 - location
  city-loc-220 - location
  city-loc-221 - location
  city-loc-222 - location
  city-loc-223 - location
  city-loc-224 - location
  city-loc-225 - location
  city-loc-226 - location
  city-loc-227 - location
  city-loc-228 - location
  city-loc-229 - location
  city-loc-230 - location
  city-loc-231 - location
  city-loc-232 - location
  city-loc-233 - location
  city-loc-234 - location
  city-loc-235 - location
  city-loc-236 - location
  city-loc-237 - location
  city-loc-238 - location
  city-loc-239 - location
  city-loc-240 - location
  city-loc-241 - location
  city-loc-242 - location
  city-loc-243 - location
  city-loc-244 - location
  city-loc-245 - location
  city-loc-246 - location
  city-loc-247 - location
  city-loc-248 - location
  city-loc-249 - location
  city-loc-250 - location
  city-loc-251 - location
  city-loc-252 - location
  city-loc-253 - location
  city-loc-254 - location
  city-loc-255 - location
  city-loc-256 - location
  city-loc-257 - location
  city-loc-258 - location
  city-loc-259 - location
  city-loc-260 - location
  city-loc-261 - location
  city-loc-262 - location
  city-loc-263 - location
  city-loc-264 - location
  city-loc-265 - location
  city-loc-266 - location
  city-loc-267 - location
  city-loc-268 - location
  city-loc-269 - location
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
  truck-13 - vehicle
  truck-14 - vehicle
  truck-15 - vehicle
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
  package-218 - package
  package-219 - package
  package-220 - package
  package-221 - package
  package-222 - package
  package-223 - package
  package-224 - package
  package-225 - package
  package-226 - package
  package-227 - package
  package-228 - package
  package-229 - package
  package-230 - package
  package-231 - package
  package-232 - package
  package-233 - package
  package-234 - package
  package-235 - package
  package-236 - package
  package-237 - package
  package-238 - package
  package-239 - package
  package-240 - package
  package-241 - package
  package-242 - package
  package-243 - package
  package-244 - package
  package-245 - package
  package-246 - package
  package-247 - package
  package-248 - package
  package-249 - package
  package-250 - package
  package-251 - package
  package-252 - package
  package-253 - package
  package-254 - package
  package-255 - package
  package-256 - package
  package-257 - package
  package-258 - package
  package-259 - package
  package-260 - package
  package-261 - package
  package-262 - package
  package-263 - package
  package-264 - package
  package-265 - package
  package-266 - package
  package-267 - package
  package-268 - package
  package-269 - package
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
  ; 1242,1777 -> 1392,1733
  (road city-loc-6 city-loc-2)
  (= (road-length city-loc-6 city-loc-2) 16)
  ; 1392,1733 -> 1242,1777
  (road city-loc-2 city-loc-6)
  (= (road-length city-loc-2 city-loc-6) 16)
  ; 650,524 -> 508,493
  (road city-loc-11 city-loc-7)
  (= (road-length city-loc-11 city-loc-7) 15)
  ; 508,493 -> 650,524
  (road city-loc-7 city-loc-11)
  (= (road-length city-loc-7 city-loc-11) 15)
  ; 274,100 -> 147,67
  (road city-loc-15 city-loc-4)
  (= (road-length city-loc-15 city-loc-4) 14)
  ; 147,67 -> 274,100
  (road city-loc-4 city-loc-15)
  (= (road-length city-loc-4 city-loc-15) 14)
  ; 339,1890 -> 375,1773
  (road city-loc-16 city-loc-5)
  (= (road-length city-loc-16 city-loc-5) 13)
  ; 375,1773 -> 339,1890
  (road city-loc-5 city-loc-16)
  (= (road-length city-loc-5 city-loc-16) 13)
  ; 1126,1270 -> 1144,1420
  (road city-loc-29 city-loc-13)
  (= (road-length city-loc-29 city-loc-13) 16)
  ; 1144,1420 -> 1126,1270
  (road city-loc-13 city-loc-29)
  (= (road-length city-loc-13 city-loc-29) 16)
  ; 827,1451 -> 757,1301
  (road city-loc-34 city-loc-21)
  (= (road-length city-loc-34 city-loc-21) 17)
  ; 757,1301 -> 827,1451
  (road city-loc-21 city-loc-34)
  (= (road-length city-loc-21 city-loc-34) 17)
  ; 1787,326 -> 1688,371
  (road city-loc-35 city-loc-30)
  (= (road-length city-loc-35 city-loc-30) 11)
  ; 1688,371 -> 1787,326
  (road city-loc-30 city-loc-35)
  (= (road-length city-loc-30 city-loc-35) 11)
  ; 509,1661 -> 609,1610
  (road city-loc-41 city-loc-9)
  (= (road-length city-loc-41 city-loc-9) 12)
  ; 609,1610 -> 509,1661
  (road city-loc-9 city-loc-41)
  (= (road-length city-loc-9 city-loc-41) 12)
  ; 547,1528 -> 609,1610
  (road city-loc-47 city-loc-9)
  (= (road-length city-loc-47 city-loc-9) 11)
  ; 609,1610 -> 547,1528
  (road city-loc-9 city-loc-47)
  (= (road-length city-loc-9 city-loc-47) 11)
  ; 547,1528 -> 509,1661
  (road city-loc-47 city-loc-41)
  (= (road-length city-loc-47 city-loc-41) 14)
  ; 509,1661 -> 547,1528
  (road city-loc-41 city-loc-47)
  (= (road-length city-loc-41 city-loc-47) 14)
  ; 965,1710 -> 1042,1595
  (road city-loc-48 city-loc-10)
  (= (road-length city-loc-48 city-loc-10) 14)
  ; 1042,1595 -> 965,1710
  (road city-loc-10 city-loc-48)
  (= (road-length city-loc-10 city-loc-48) 14)
  ; 1768,1185 -> 1826,1306
  (road city-loc-50 city-loc-45)
  (= (road-length city-loc-50 city-loc-45) 14)
  ; 1826,1306 -> 1768,1185
  (road city-loc-45 city-loc-50)
  (= (road-length city-loc-45 city-loc-50) 14)
  ; 1472,710 -> 1596,702
  (road city-loc-53 city-loc-18)
  (= (road-length city-loc-53 city-loc-18) 13)
  ; 1596,702 -> 1472,710
  (road city-loc-18 city-loc-53)
  (= (road-length city-loc-18 city-loc-53) 13)
  ; 1961,1030 -> 1797,1011
  (road city-loc-55 city-loc-17)
  (= (road-length city-loc-55 city-loc-17) 17)
  ; 1797,1011 -> 1961,1030
  (road city-loc-17 city-loc-55)
  (= (road-length city-loc-17 city-loc-55) 17)
  ; 758,176 -> 608,133
  (road city-loc-57 city-loc-19)
  (= (road-length city-loc-57 city-loc-19) 16)
  ; 608,133 -> 758,176
  (road city-loc-19 city-loc-57)
  (= (road-length city-loc-19 city-loc-57) 16)
  ; 1439,815 -> 1472,710
  (road city-loc-58 city-loc-53)
  (= (road-length city-loc-58 city-loc-53) 11)
  ; 1472,710 -> 1439,815
  (road city-loc-53 city-loc-58)
  (= (road-length city-loc-53 city-loc-58) 11)
  ; 1256,1573 -> 1382,1518
  (road city-loc-59 city-loc-46)
  (= (road-length city-loc-59 city-loc-46) 14)
  ; 1382,1518 -> 1256,1573
  (road city-loc-46 city-loc-59)
  (= (road-length city-loc-46 city-loc-59) 14)
  ; 1255,1252 -> 1126,1270
  (road city-loc-65 city-loc-29)
  (= (road-length city-loc-65 city-loc-29) 13)
  ; 1126,1270 -> 1255,1252
  (road city-loc-29 city-loc-65)
  (= (road-length city-loc-29 city-loc-65) 13)
  ; 367,1083 -> 452,1143
  (road city-loc-66 city-loc-60)
  (= (road-length city-loc-66 city-loc-60) 11)
  ; 452,1143 -> 367,1083
  (road city-loc-60 city-loc-66)
  (= (road-length city-loc-60 city-loc-66) 11)
  ; 1692,1997 -> 1581,1971
  (road city-loc-69 city-loc-3)
  (= (road-length city-loc-69 city-loc-3) 12)
  ; 1581,1971 -> 1692,1997
  (road city-loc-3 city-loc-69)
  (= (road-length city-loc-3 city-loc-69) 12)
  ; 1692,1997 -> 1821,2048
  (road city-loc-69 city-loc-68)
  (= (road-length city-loc-69 city-loc-68) 14)
  ; 1821,2048 -> 1692,1997
  (road city-loc-68 city-loc-69)
  (= (road-length city-loc-68 city-loc-69) 14)
  ; 1474,176 -> 1618,141
  (road city-loc-70 city-loc-62)
  (= (road-length city-loc-70 city-loc-62) 15)
  ; 1618,141 -> 1474,176
  (road city-loc-62 city-loc-70)
  (= (road-length city-loc-62 city-loc-70) 15)
  ; 860,2235 -> 925,2086
  (road city-loc-71 city-loc-64)
  (= (road-length city-loc-71 city-loc-64) 17)
  ; 925,2086 -> 860,2235
  (road city-loc-64 city-loc-71)
  (= (road-length city-loc-64 city-loc-71) 17)
  ; 1054,2149 -> 1150,2100
  (road city-loc-72 city-loc-54)
  (= (road-length city-loc-72 city-loc-54) 11)
  ; 1150,2100 -> 1054,2149
  (road city-loc-54 city-loc-72)
  (= (road-length city-loc-54 city-loc-72) 11)
  ; 1054,2149 -> 925,2086
  (road city-loc-72 city-loc-64)
  (= (road-length city-loc-72 city-loc-64) 15)
  ; 925,2086 -> 1054,2149
  (road city-loc-64 city-loc-72)
  (= (road-length city-loc-64 city-loc-72) 15)
  ; 1347,405 -> 1331,266
  (road city-loc-73 city-loc-23)
  (= (road-length city-loc-73 city-loc-23) 14)
  ; 1331,266 -> 1347,405
  (road city-loc-23 city-loc-73)
  (= (road-length city-loc-23 city-loc-73) 14)
  ; 1730,604 -> 1596,702
  (road city-loc-74 city-loc-18)
  (= (road-length city-loc-74 city-loc-18) 17)
  ; 1596,702 -> 1730,604
  (road city-loc-18 city-loc-74)
  (= (road-length city-loc-18 city-loc-74) 17)
  ; 1006,1371 -> 1144,1420
  (road city-loc-76 city-loc-13)
  (= (road-length city-loc-76 city-loc-13) 15)
  ; 1144,1420 -> 1006,1371
  (road city-loc-13 city-loc-76)
  (= (road-length city-loc-13 city-loc-76) 15)
  ; 1006,1371 -> 1126,1270
  (road city-loc-76 city-loc-29)
  (= (road-length city-loc-76 city-loc-29) 16)
  ; 1126,1270 -> 1006,1371
  (road city-loc-29 city-loc-76)
  (= (road-length city-loc-29 city-loc-76) 16)
  ; 1122,1833 -> 1242,1777
  (road city-loc-78 city-loc-6)
  (= (road-length city-loc-78 city-loc-6) 14)
  ; 1242,1777 -> 1122,1833
  (road city-loc-6 city-loc-78)
  (= (road-length city-loc-6 city-loc-78) 14)
  ; 962,1008 -> 1061,936
  (road city-loc-81 city-loc-39)
  (= (road-length city-loc-81 city-loc-39) 13)
  ; 1061,936 -> 962,1008
  (road city-loc-39 city-loc-81)
  (= (road-length city-loc-39 city-loc-81) 13)
  ; 2238,1750 -> 2204,1906
  (road city-loc-83 city-loc-37)
  (= (road-length city-loc-83 city-loc-37) 16)
  ; 2204,1906 -> 2238,1750
  (road city-loc-37 city-loc-83)
  (= (road-length city-loc-37 city-loc-83) 16)
  ; 1133,128 -> 1226,63
  (road city-loc-86 city-loc-79)
  (= (road-length city-loc-86 city-loc-79) 12)
  ; 1226,63 -> 1133,128
  (road city-loc-79 city-loc-86)
  (= (road-length city-loc-79 city-loc-86) 12)
  ; 1991,790 -> 2120,888
  (road city-loc-87 city-loc-8)
  (= (road-length city-loc-87 city-loc-8) 17)
  ; 2120,888 -> 1991,790
  (road city-loc-8 city-loc-87)
  (= (road-length city-loc-8 city-loc-87) 17)
  ; 807,1552 -> 827,1451
  (road city-loc-88 city-loc-34)
  (= (road-length city-loc-88 city-loc-34) 11)
  ; 827,1451 -> 807,1552
  (road city-loc-34 city-loc-88)
  (= (road-length city-loc-34 city-loc-88) 11)
  ; 807,1552 -> 774,1684
  (road city-loc-88 city-loc-52)
  (= (road-length city-loc-88 city-loc-52) 14)
  ; 774,1684 -> 807,1552
  (road city-loc-52 city-loc-88)
  (= (road-length city-loc-52 city-loc-88) 14)
  ; 1362,1893 -> 1392,1733
  (road city-loc-90 city-loc-2)
  (= (road-length city-loc-90 city-loc-2) 17)
  ; 1392,1733 -> 1362,1893
  (road city-loc-2 city-loc-90)
  (= (road-length city-loc-2 city-loc-90) 17)
  ; 1362,1893 -> 1242,1777
  (road city-loc-90 city-loc-6)
  (= (road-length city-loc-90 city-loc-6) 17)
  ; 1242,1777 -> 1362,1893
  (road city-loc-6 city-loc-90)
  (= (road-length city-loc-6 city-loc-90) 17)
  ; 1362,1893 -> 1415,2013
  (road city-loc-90 city-loc-27)
  (= (road-length city-loc-90 city-loc-27) 14)
  ; 1415,2013 -> 1362,1893
  (road city-loc-27 city-loc-90)
  (= (road-length city-loc-27 city-loc-90) 14)
  ; 519,1818 -> 375,1773
  (road city-loc-92 city-loc-5)
  (= (road-length city-loc-92 city-loc-5) 16)
  ; 375,1773 -> 519,1818
  (road city-loc-5 city-loc-92)
  (= (road-length city-loc-5 city-loc-92) 16)
  ; 519,1818 -> 612,1893
  (road city-loc-92 city-loc-12)
  (= (road-length city-loc-92 city-loc-12) 12)
  ; 612,1893 -> 519,1818
  (road city-loc-12 city-loc-92)
  (= (road-length city-loc-12 city-loc-92) 12)
  ; 519,1818 -> 509,1661
  (road city-loc-92 city-loc-41)
  (= (road-length city-loc-92 city-loc-41) 16)
  ; 509,1661 -> 519,1818
  (road city-loc-41 city-loc-92)
  (= (road-length city-loc-41 city-loc-92) 16)
  ; 530,635 -> 508,493
  (road city-loc-93 city-loc-7)
  (= (road-length city-loc-93 city-loc-7) 15)
  ; 508,493 -> 530,635
  (road city-loc-7 city-loc-93)
  (= (road-length city-loc-7 city-loc-93) 15)
  ; 530,635 -> 650,524
  (road city-loc-93 city-loc-11)
  (= (road-length city-loc-93 city-loc-11) 17)
  ; 650,524 -> 530,635
  (road city-loc-11 city-loc-93)
  (= (road-length city-loc-11 city-loc-93) 17)
  ; 412,1460 -> 547,1528
  (road city-loc-94 city-loc-47)
  (= (road-length city-loc-94 city-loc-47) 16)
  ; 547,1528 -> 412,1460
  (road city-loc-47 city-loc-94)
  (= (road-length city-loc-47 city-loc-94) 16)
  ; 1215,201 -> 1331,266
  (road city-loc-96 city-loc-23)
  (= (road-length city-loc-96 city-loc-23) 14)
  ; 1331,266 -> 1215,201
  (road city-loc-23 city-loc-96)
  (= (road-length city-loc-23 city-loc-96) 14)
  ; 1215,201 -> 1226,63
  (road city-loc-96 city-loc-79)
  (= (road-length city-loc-96 city-loc-79) 14)
  ; 1226,63 -> 1215,201
  (road city-loc-79 city-loc-96)
  (= (road-length city-loc-79 city-loc-96) 14)
  ; 1215,201 -> 1133,128
  (road city-loc-96 city-loc-86)
  (= (road-length city-loc-96 city-loc-86) 11)
  ; 1133,128 -> 1215,201
  (road city-loc-86 city-loc-96)
  (= (road-length city-loc-86 city-loc-96) 11)
  ; 2146,421 -> 2152,287
  (road city-loc-97 city-loc-33)
  (= (road-length city-loc-97 city-loc-33) 14)
  ; 2152,287 -> 2146,421
  (road city-loc-33 city-loc-97)
  (= (road-length city-loc-33 city-loc-97) 14)
  ; 545,244 -> 608,133
  (road city-loc-98 city-loc-19)
  (= (road-length city-loc-98 city-loc-19) 13)
  ; 608,133 -> 545,244
  (road city-loc-19 city-loc-98)
  (= (road-length city-loc-19 city-loc-98) 13)
  ; 422,238 -> 384,355
  (road city-loc-100 city-loc-85)
  (= (road-length city-loc-100 city-loc-85) 13)
  ; 384,355 -> 422,238
  (road city-loc-85 city-loc-100)
  (= (road-length city-loc-85 city-loc-100) 13)
  ; 422,238 -> 545,244
  (road city-loc-100 city-loc-98)
  (= (road-length city-loc-100 city-loc-98) 13)
  ; 545,244 -> 422,238
  (road city-loc-98 city-loc-100)
  (= (road-length city-loc-98 city-loc-100) 13)
  ; 144,612 -> 87,732
  (road city-loc-103 city-loc-20)
  (= (road-length city-loc-103 city-loc-20) 14)
  ; 87,732 -> 144,612
  (road city-loc-20 city-loc-103)
  (= (road-length city-loc-20 city-loc-103) 14)
  ; 567,2035 -> 612,1893
  (road city-loc-104 city-loc-12)
  (= (road-length city-loc-104 city-loc-12) 15)
  ; 612,1893 -> 567,2035
  (road city-loc-12 city-loc-104)
  (= (road-length city-loc-12 city-loc-104) 15)
  ; 567,2035 -> 468,2164
  (road city-loc-104 city-loc-40)
  (= (road-length city-loc-104 city-loc-40) 17)
  ; 468,2164 -> 567,2035
  (road city-loc-40 city-loc-104)
  (= (road-length city-loc-40 city-loc-104) 17)
  ; 567,2035 -> 721,2047
  (road city-loc-104 city-loc-82)
  (= (road-length city-loc-104 city-loc-82) 16)
  ; 721,2047 -> 567,2035
  (road city-loc-82 city-loc-104)
  (= (road-length city-loc-82 city-loc-104) 16)
  ; 2079,1519 -> 2207,1495
  (road city-loc-105 city-loc-28)
  (= (road-length city-loc-105 city-loc-28) 13)
  ; 2207,1495 -> 2079,1519
  (road city-loc-28 city-loc-105)
  (= (road-length city-loc-28 city-loc-105) 13)
  ; 2079,1519 -> 2031,1622
  (road city-loc-105 city-loc-80)
  (= (road-length city-loc-105 city-loc-80) 12)
  ; 2031,1622 -> 2079,1519
  (road city-loc-80 city-loc-105)
  (= (road-length city-loc-80 city-loc-105) 12)
  ; 708,2157 -> 721,2047
  (road city-loc-107 city-loc-82)
  (= (road-length city-loc-107 city-loc-82) 12)
  ; 721,2047 -> 708,2157
  (road city-loc-82 city-loc-107)
  (= (road-length city-loc-82 city-loc-107) 12)
  ; 408,702 -> 530,635
  (road city-loc-108 city-loc-93)
  (= (road-length city-loc-108 city-loc-93) 14)
  ; 530,635 -> 408,702
  (road city-loc-93 city-loc-108)
  (= (road-length city-loc-93 city-loc-108) 14)
  ; 408,702 -> 328,846
  (road city-loc-108 city-loc-95)
  (= (road-length city-loc-108 city-loc-95) 17)
  ; 328,846 -> 408,702
  (road city-loc-95 city-loc-108)
  (= (road-length city-loc-95 city-loc-108) 17)
  ; 169,308 -> 49,259
  (road city-loc-110 city-loc-14)
  (= (road-length city-loc-110 city-loc-14) 13)
  ; 49,259 -> 169,308
  (road city-loc-14 city-loc-110)
  (= (road-length city-loc-14 city-loc-110) 13)
  ; 545,743 -> 530,635
  (road city-loc-111 city-loc-93)
  (= (road-length city-loc-111 city-loc-93) 11)
  ; 530,635 -> 545,743
  (road city-loc-93 city-loc-111)
  (= (road-length city-loc-93 city-loc-111) 11)
  ; 545,743 -> 408,702
  (road city-loc-111 city-loc-108)
  (= (road-length city-loc-111 city-loc-108) 15)
  ; 408,702 -> 545,743
  (road city-loc-108 city-loc-111)
  (= (road-length city-loc-108 city-loc-111) 15)
  ; 960,880 -> 1061,936
  (road city-loc-112 city-loc-39)
  (= (road-length city-loc-112 city-loc-39) 12)
  ; 1061,936 -> 960,880
  (road city-loc-39 city-loc-112)
  (= (road-length city-loc-39 city-loc-112) 12)
  ; 960,880 -> 941,725
  (road city-loc-112 city-loc-67)
  (= (road-length city-loc-112 city-loc-67) 16)
  ; 941,725 -> 960,880
  (road city-loc-67 city-loc-112)
  (= (road-length city-loc-67 city-loc-112) 16)
  ; 960,880 -> 962,1008
  (road city-loc-112 city-loc-81)
  (= (road-length city-loc-112 city-loc-81) 13)
  ; 962,1008 -> 960,880
  (road city-loc-81 city-loc-112)
  (= (road-length city-loc-81 city-loc-112) 13)
  ; 730,434 -> 650,524
  (road city-loc-113 city-loc-11)
  (= (road-length city-loc-113 city-loc-11) 12)
  ; 650,524 -> 730,434
  (road city-loc-11 city-loc-113)
  (= (road-length city-loc-11 city-loc-113) 12)
  ; 730,434 -> 818,503
  (road city-loc-113 city-loc-49)
  (= (road-length city-loc-113 city-loc-49) 12)
  ; 818,503 -> 730,434
  (road city-loc-49 city-loc-113)
  (= (road-length city-loc-49 city-loc-113) 12)
  ; 186,1942 -> 339,1890
  (road city-loc-114 city-loc-16)
  (= (road-length city-loc-114 city-loc-16) 17)
  ; 339,1890 -> 186,1942
  (road city-loc-16 city-loc-114)
  (= (road-length city-loc-16 city-loc-114) 17)
  ; 186,1942 -> 142,2083
  (road city-loc-114 city-loc-109)
  (= (road-length city-loc-114 city-loc-109) 15)
  ; 142,2083 -> 186,1942
  (road city-loc-109 city-loc-114)
  (= (road-length city-loc-109 city-loc-114) 15)
  ; 1913,1819 -> 2024,1881
  (road city-loc-115 city-loc-61)
  (= (road-length city-loc-115 city-loc-61) 13)
  ; 2024,1881 -> 1913,1819
  (road city-loc-61 city-loc-115)
  (= (road-length city-loc-61 city-loc-115) 13)
  ; 925,1961 -> 925,2086
  (road city-loc-116 city-loc-64)
  (= (road-length city-loc-116 city-loc-64) 13)
  ; 925,2086 -> 925,1961
  (road city-loc-64 city-loc-116)
  (= (road-length city-loc-64 city-loc-116) 13)
  ; 147,1776 -> 235,1646
  (road city-loc-117 city-loc-84)
  (= (road-length city-loc-117 city-loc-84) 16)
  ; 235,1646 -> 147,1776
  (road city-loc-84 city-loc-117)
  (= (road-length city-loc-84 city-loc-117) 16)
  ; 120,1442 -> 77,1572
  (road city-loc-118 city-loc-25)
  (= (road-length city-loc-118 city-loc-25) 14)
  ; 77,1572 -> 120,1442
  (road city-loc-25 city-loc-118)
  (= (road-length city-loc-25 city-loc-118) 14)
  ; 1021,389 -> 907,355
  (road city-loc-119 city-loc-31)
  (= (road-length city-loc-119 city-loc-31) 12)
  ; 907,355 -> 1021,389
  (road city-loc-31 city-loc-119)
  (= (road-length city-loc-31 city-loc-119) 12)
  ; 1021,389 -> 1057,496
  (road city-loc-119 city-loc-38)
  (= (road-length city-loc-119 city-loc-38) 12)
  ; 1057,496 -> 1021,389
  (road city-loc-38 city-loc-119)
  (= (road-length city-loc-38 city-loc-119) 12)
  ; 1682,876 -> 1571,925
  (road city-loc-120 city-loc-44)
  (= (road-length city-loc-120 city-loc-44) 13)
  ; 1571,925 -> 1682,876
  (road city-loc-44 city-loc-120)
  (= (road-length city-loc-44 city-loc-120) 13)
  ; 933,1142 -> 962,1008
  (road city-loc-121 city-loc-81)
  (= (road-length city-loc-121 city-loc-81) 14)
  ; 962,1008 -> 933,1142
  (road city-loc-81 city-loc-121)
  (= (road-length city-loc-81 city-loc-121) 14)
  ; 773,1164 -> 757,1301
  (road city-loc-122 city-loc-21)
  (= (road-length city-loc-122 city-loc-21) 14)
  ; 757,1301 -> 773,1164
  (road city-loc-21 city-loc-122)
  (= (road-length city-loc-21 city-loc-122) 14)
  ; 773,1164 -> 933,1142
  (road city-loc-122 city-loc-121)
  (= (road-length city-loc-122 city-loc-121) 17)
  ; 933,1142 -> 773,1164
  (road city-loc-121 city-loc-122)
  (= (road-length city-loc-121 city-loc-122) 17)
  ; 1503,80 -> 1618,141
  (road city-loc-125 city-loc-62)
  (= (road-length city-loc-125 city-loc-62) 13)
  ; 1618,141 -> 1503,80
  (road city-loc-62 city-loc-125)
  (= (road-length city-loc-62 city-loc-125) 13)
  ; 1503,80 -> 1474,176
  (road city-loc-125 city-loc-70)
  (= (road-length city-loc-125 city-loc-70) 10)
  ; 1474,176 -> 1503,80
  (road city-loc-70 city-loc-125)
  (= (road-length city-loc-70 city-loc-125) 10)
  ; 1098,1073 -> 1061,936
  (road city-loc-126 city-loc-39)
  (= (road-length city-loc-126 city-loc-39) 15)
  ; 1061,936 -> 1098,1073
  (road city-loc-39 city-loc-126)
  (= (road-length city-loc-39 city-loc-126) 15)
  ; 1098,1073 -> 962,1008
  (road city-loc-126 city-loc-81)
  (= (road-length city-loc-126 city-loc-81) 16)
  ; 962,1008 -> 1098,1073
  (road city-loc-81 city-loc-126)
  (= (road-length city-loc-81 city-loc-126) 16)
  ; 2241,860 -> 2120,888
  (road city-loc-127 city-loc-8)
  (= (road-length city-loc-127 city-loc-8) 13)
  ; 2120,888 -> 2241,860
  (road city-loc-8 city-loc-127)
  (= (road-length city-loc-8 city-loc-127) 13)
  ; 1305,1141 -> 1255,1252
  (road city-loc-128 city-loc-65)
  (= (road-length city-loc-128 city-loc-65) 13)
  ; 1255,1252 -> 1305,1141
  (road city-loc-65 city-loc-128)
  (= (road-length city-loc-65 city-loc-128) 13)
  ; 1305,1141 -> 1420,1065
  (road city-loc-128 city-loc-99)
  (= (road-length city-loc-128 city-loc-99) 14)
  ; 1420,1065 -> 1305,1141
  (road city-loc-99 city-loc-128)
  (= (road-length city-loc-99 city-loc-128) 14)
  ; 821,625 -> 818,503
  (road city-loc-129 city-loc-49)
  (= (road-length city-loc-129 city-loc-49) 13)
  ; 818,503 -> 821,625
  (road city-loc-49 city-loc-129)
  (= (road-length city-loc-49 city-loc-129) 13)
  ; 821,625 -> 941,725
  (road city-loc-129 city-loc-67)
  (= (road-length city-loc-129 city-loc-67) 16)
  ; 941,725 -> 821,625
  (road city-loc-67 city-loc-129)
  (= (road-length city-loc-67 city-loc-129) 16)
  ; 654,1438 -> 540,1322
  (road city-loc-130 city-loc-24)
  (= (road-length city-loc-130 city-loc-24) 17)
  ; 540,1322 -> 654,1438
  (road city-loc-24 city-loc-130)
  (= (road-length city-loc-24 city-loc-130) 17)
  ; 654,1438 -> 547,1528
  (road city-loc-130 city-loc-47)
  (= (road-length city-loc-130 city-loc-47) 14)
  ; 547,1528 -> 654,1438
  (road city-loc-47 city-loc-130)
  (= (road-length city-loc-47 city-loc-130) 14)
  ; 759,1929 -> 612,1893
  (road city-loc-131 city-loc-12)
  (= (road-length city-loc-131 city-loc-12) 16)
  ; 612,1893 -> 759,1929
  (road city-loc-12 city-loc-131)
  (= (road-length city-loc-12 city-loc-131) 16)
  ; 759,1929 -> 721,2047
  (road city-loc-131 city-loc-82)
  (= (road-length city-loc-131 city-loc-82) 13)
  ; 721,2047 -> 759,1929
  (road city-loc-82 city-loc-131)
  (= (road-length city-loc-82 city-loc-131) 13)
  ; 157,2226 -> 142,2083
  (road city-loc-132 city-loc-109)
  (= (road-length city-loc-132 city-loc-109) 15)
  ; 142,2083 -> 157,2226
  (road city-loc-109 city-loc-132)
  (= (road-length city-loc-109 city-loc-132) 15)
  ; 1457,1598 -> 1392,1733
  (road city-loc-133 city-loc-2)
  (= (road-length city-loc-133 city-loc-2) 15)
  ; 1392,1733 -> 1457,1598
  (road city-loc-2 city-loc-133)
  (= (road-length city-loc-2 city-loc-133) 15)
  ; 1457,1598 -> 1382,1518
  (road city-loc-133 city-loc-46)
  (= (road-length city-loc-133 city-loc-46) 11)
  ; 1382,1518 -> 1457,1598
  (road city-loc-46 city-loc-133)
  (= (road-length city-loc-46 city-loc-133) 11)
  ; 1457,1598 -> 1589,1620
  (road city-loc-133 city-loc-101)
  (= (road-length city-loc-133 city-loc-101) 14)
  ; 1589,1620 -> 1457,1598
  (road city-loc-101 city-loc-133)
  (= (road-length city-loc-101 city-loc-133) 14)
  ; 780,1025 -> 773,1164
  (road city-loc-134 city-loc-122)
  (= (road-length city-loc-134 city-loc-122) 14)
  ; 773,1164 -> 780,1025
  (road city-loc-122 city-loc-134)
  (= (road-length city-loc-122 city-loc-134) 14)
  ; 2037,289 -> 2152,287
  (road city-loc-135 city-loc-33)
  (= (road-length city-loc-135 city-loc-33) 12)
  ; 2152,287 -> 2037,289
  (road city-loc-33 city-loc-135)
  (= (road-length city-loc-33 city-loc-135) 12)
  ; 1864,931 -> 1797,1011
  (road city-loc-136 city-loc-17)
  (= (road-length city-loc-136 city-loc-17) 11)
  ; 1797,1011 -> 1864,931
  (road city-loc-17 city-loc-136)
  (= (road-length city-loc-17 city-loc-136) 11)
  ; 1864,931 -> 1961,1030
  (road city-loc-136 city-loc-55)
  (= (road-length city-loc-136 city-loc-55) 14)
  ; 1961,1030 -> 1864,931
  (road city-loc-55 city-loc-136)
  (= (road-length city-loc-55 city-loc-136) 14)
  ; 355,1672 -> 375,1773
  (road city-loc-137 city-loc-5)
  (= (road-length city-loc-137 city-loc-5) 11)
  ; 375,1773 -> 355,1672
  (road city-loc-5 city-loc-137)
  (= (road-length city-loc-5 city-loc-137) 11)
  ; 355,1672 -> 509,1661
  (road city-loc-137 city-loc-41)
  (= (road-length city-loc-137 city-loc-41) 16)
  ; 509,1661 -> 355,1672
  (road city-loc-41 city-loc-137)
  (= (road-length city-loc-41 city-loc-137) 16)
  ; 355,1672 -> 235,1646
  (road city-loc-137 city-loc-84)
  (= (road-length city-loc-137 city-loc-84) 13)
  ; 235,1646 -> 355,1672
  (road city-loc-84 city-loc-137)
  (= (road-length city-loc-84 city-loc-137) 13)
  ; 1546,1773 -> 1392,1733
  (road city-loc-138 city-loc-2)
  (= (road-length city-loc-138 city-loc-2) 16)
  ; 1392,1733 -> 1546,1773
  (road city-loc-2 city-loc-138)
  (= (road-length city-loc-2 city-loc-138) 16)
  ; 1546,1773 -> 1589,1620
  (road city-loc-138 city-loc-101)
  (= (road-length city-loc-138 city-loc-101) 16)
  ; 1589,1620 -> 1546,1773
  (road city-loc-101 city-loc-138)
  (= (road-length city-loc-101 city-loc-138) 16)
  ; 848,1842 -> 925,1961
  (road city-loc-139 city-loc-116)
  (= (road-length city-loc-139 city-loc-116) 15)
  ; 925,1961 -> 848,1842
  (road city-loc-116 city-loc-139)
  (= (road-length city-loc-116 city-loc-139) 15)
  ; 848,1842 -> 759,1929
  (road city-loc-139 city-loc-131)
  (= (road-length city-loc-139 city-loc-131) 13)
  ; 759,1929 -> 848,1842
  (road city-loc-131 city-loc-139)
  (= (road-length city-loc-131 city-loc-139) 13)
  ; 829,913 -> 962,1008
  (road city-loc-140 city-loc-81)
  (= (road-length city-loc-140 city-loc-81) 17)
  ; 962,1008 -> 829,913
  (road city-loc-81 city-loc-140)
  (= (road-length city-loc-81 city-loc-140) 17)
  ; 829,913 -> 960,880
  (road city-loc-140 city-loc-112)
  (= (road-length city-loc-140 city-loc-112) 14)
  ; 960,880 -> 829,913
  (road city-loc-112 city-loc-140)
  (= (road-length city-loc-112 city-loc-140) 14)
  ; 829,913 -> 780,1025
  (road city-loc-140 city-loc-134)
  (= (road-length city-loc-140 city-loc-134) 13)
  ; 780,1025 -> 829,913
  (road city-loc-134 city-loc-140)
  (= (road-length city-loc-134 city-loc-140) 13)
  ; 1541,472 -> 1519,343
  (road city-loc-141 city-loc-106)
  (= (road-length city-loc-141 city-loc-106) 14)
  ; 1519,343 -> 1541,472
  (road city-loc-106 city-loc-141)
  (= (road-length city-loc-106 city-loc-141) 14)
  ; 394,603 -> 508,493
  (road city-loc-142 city-loc-7)
  (= (road-length city-loc-142 city-loc-7) 16)
  ; 508,493 -> 394,603
  (road city-loc-7 city-loc-142)
  (= (road-length city-loc-7 city-loc-142) 16)
  ; 394,603 -> 269,498
  (road city-loc-142 city-loc-42)
  (= (road-length city-loc-142 city-loc-42) 17)
  ; 269,498 -> 394,603
  (road city-loc-42 city-loc-142)
  (= (road-length city-loc-42 city-loc-142) 17)
  ; 394,603 -> 530,635
  (road city-loc-142 city-loc-93)
  (= (road-length city-loc-142 city-loc-93) 14)
  ; 530,635 -> 394,603
  (road city-loc-93 city-loc-142)
  (= (road-length city-loc-93 city-loc-142) 14)
  ; 394,603 -> 408,702
  (road city-loc-142 city-loc-108)
  (= (road-length city-loc-142 city-loc-108) 10)
  ; 408,702 -> 394,603
  (road city-loc-108 city-loc-142)
  (= (road-length city-loc-108 city-loc-142) 10)
  ; 332,1570 -> 235,1646
  (road city-loc-143 city-loc-84)
  (= (road-length city-loc-143 city-loc-84) 13)
  ; 235,1646 -> 332,1570
  (road city-loc-84 city-loc-143)
  (= (road-length city-loc-84 city-loc-143) 13)
  ; 332,1570 -> 412,1460
  (road city-loc-143 city-loc-94)
  (= (road-length city-loc-143 city-loc-94) 14)
  ; 412,1460 -> 332,1570
  (road city-loc-94 city-loc-143)
  (= (road-length city-loc-94 city-loc-143) 14)
  ; 332,1570 -> 355,1672
  (road city-loc-143 city-loc-137)
  (= (road-length city-loc-143 city-loc-137) 11)
  ; 355,1672 -> 332,1570
  (road city-loc-137 city-loc-143)
  (= (road-length city-loc-137 city-loc-143) 11)
  ; 519,863 -> 545,743
  (road city-loc-144 city-loc-111)
  (= (road-length city-loc-144 city-loc-111) 13)
  ; 545,743 -> 519,863
  (road city-loc-111 city-loc-144)
  (= (road-length city-loc-111 city-loc-144) 13)
  ; 1458,1251 -> 1549,1173
  (road city-loc-145 city-loc-36)
  (= (road-length city-loc-145 city-loc-36) 12)
  ; 1549,1173 -> 1458,1251
  (road city-loc-36 city-loc-145)
  (= (road-length city-loc-36 city-loc-145) 12)
  ; 1458,1251 -> 1410,1343
  (road city-loc-145 city-loc-124)
  (= (road-length city-loc-145 city-loc-124) 11)
  ; 1410,1343 -> 1458,1251
  (road city-loc-124 city-loc-145)
  (= (road-length city-loc-124 city-loc-145) 11)
  ; 2235,1097 -> 2241,1258
  (road city-loc-146 city-loc-43)
  (= (road-length city-loc-146 city-loc-43) 17)
  ; 2241,1258 -> 2235,1097
  (road city-loc-43 city-loc-146)
  (= (road-length city-loc-43 city-loc-146) 17)
  ; 724,678 -> 821,625
  (road city-loc-147 city-loc-129)
  (= (road-length city-loc-147 city-loc-129) 12)
  ; 821,625 -> 724,678
  (road city-loc-129 city-loc-147)
  (= (road-length city-loc-129 city-loc-147) 12)
  ; 1033,228 -> 1133,128
  (road city-loc-148 city-loc-86)
  (= (road-length city-loc-148 city-loc-86) 15)
  ; 1133,128 -> 1033,228
  (road city-loc-86 city-loc-148)
  (= (road-length city-loc-86 city-loc-148) 15)
  ; 1033,228 -> 1021,389
  (road city-loc-148 city-loc-119)
  (= (road-length city-loc-148 city-loc-119) 17)
  ; 1021,389 -> 1033,228
  (road city-loc-119 city-loc-148)
  (= (road-length city-loc-119 city-loc-148) 17)
  ; 1937,297 -> 1936,452
  (road city-loc-149 city-loc-32)
  (= (road-length city-loc-149 city-loc-32) 16)
  ; 1936,452 -> 1937,297
  (road city-loc-32 city-loc-149)
  (= (road-length city-loc-32 city-loc-149) 16)
  ; 1937,297 -> 1787,326
  (road city-loc-149 city-loc-35)
  (= (road-length city-loc-149 city-loc-35) 16)
  ; 1787,326 -> 1937,297
  (road city-loc-35 city-loc-149)
  (= (road-length city-loc-35 city-loc-149) 16)
  ; 1937,297 -> 2037,289
  (road city-loc-149 city-loc-135)
  (= (road-length city-loc-149 city-loc-135) 10)
  ; 2037,289 -> 1937,297
  (road city-loc-135 city-loc-149)
  (= (road-length city-loc-135 city-loc-149) 10)
  ; 1586,2106 -> 1525,2195
  (road city-loc-150 city-loc-1)
  (= (road-length city-loc-150 city-loc-1) 11)
  ; 1525,2195 -> 1586,2106
  (road city-loc-1 city-loc-150)
  (= (road-length city-loc-1 city-loc-150) 11)
  ; 1586,2106 -> 1581,1971
  (road city-loc-150 city-loc-3)
  (= (road-length city-loc-150 city-loc-3) 14)
  ; 1581,1971 -> 1586,2106
  (road city-loc-3 city-loc-150)
  (= (road-length city-loc-3 city-loc-150) 14)
  ; 1586,2106 -> 1692,1997
  (road city-loc-150 city-loc-69)
  (= (road-length city-loc-150 city-loc-69) 16)
  ; 1692,1997 -> 1586,2106
  (road city-loc-69 city-loc-150)
  (= (road-length city-loc-69 city-loc-150) 16)
  ; 633,324 -> 545,244
  (road city-loc-151 city-loc-98)
  (= (road-length city-loc-151 city-loc-98) 12)
  ; 545,244 -> 633,324
  (road city-loc-98 city-loc-151)
  (= (road-length city-loc-98 city-loc-151) 12)
  ; 633,324 -> 730,434
  (road city-loc-151 city-loc-113)
  (= (road-length city-loc-151 city-loc-113) 15)
  ; 730,434 -> 633,324
  (road city-loc-113 city-loc-151)
  (= (road-length city-loc-113 city-loc-151) 15)
  ; 72,980 -> 179,1055
  (road city-loc-152 city-loc-75)
  (= (road-length city-loc-152 city-loc-75) 14)
  ; 179,1055 -> 72,980
  (road city-loc-75 city-loc-152)
  (= (road-length city-loc-75 city-loc-152) 14)
  ; 1167,361 -> 1215,201
  (road city-loc-153 city-loc-96)
  (= (road-length city-loc-153 city-loc-96) 17)
  ; 1215,201 -> 1167,361
  (road city-loc-96 city-loc-153)
  (= (road-length city-loc-96 city-loc-153) 17)
  ; 1167,361 -> 1021,389
  (road city-loc-153 city-loc-119)
  (= (road-length city-loc-153 city-loc-119) 15)
  ; 1021,389 -> 1167,361
  (road city-loc-119 city-loc-153)
  (= (road-length city-loc-119 city-loc-153) 15)
  ; 2210,525 -> 2162,630
  (road city-loc-154 city-loc-51)
  (= (road-length city-loc-154 city-loc-51) 12)
  ; 2162,630 -> 2210,525
  (road city-loc-51 city-loc-154)
  (= (road-length city-loc-51 city-loc-154) 12)
  ; 2210,525 -> 2146,421
  (road city-loc-154 city-loc-97)
  (= (road-length city-loc-154 city-loc-97) 13)
  ; 2146,421 -> 2210,525
  (road city-loc-97 city-loc-154)
  (= (road-length city-loc-97 city-loc-154) 13)
  ; 1697,710 -> 1596,702
  (road city-loc-155 city-loc-18)
  (= (road-length city-loc-155 city-loc-18) 11)
  ; 1596,702 -> 1697,710
  (road city-loc-18 city-loc-155)
  (= (road-length city-loc-18 city-loc-155) 11)
  ; 1697,710 -> 1730,604
  (road city-loc-155 city-loc-74)
  (= (road-length city-loc-155 city-loc-74) 12)
  ; 1730,604 -> 1697,710
  (road city-loc-74 city-loc-155)
  (= (road-length city-loc-74 city-loc-155) 12)
  ; 1697,710 -> 1682,876
  (road city-loc-155 city-loc-120)
  (= (road-length city-loc-155 city-loc-120) 17)
  ; 1682,876 -> 1697,710
  (road city-loc-120 city-loc-155)
  (= (road-length city-loc-120 city-loc-155) 17)
  ; 68,879 -> 87,732
  (road city-loc-156 city-loc-20)
  (= (road-length city-loc-156 city-loc-20) 15)
  ; 87,732 -> 68,879
  (road city-loc-20 city-loc-156)
  (= (road-length city-loc-20 city-loc-156) 15)
  ; 68,879 -> 72,980
  (road city-loc-156 city-loc-152)
  (= (road-length city-loc-156 city-loc-152) 11)
  ; 72,980 -> 68,879
  (road city-loc-152 city-loc-156)
  (= (road-length city-loc-152 city-loc-156) 11)
  ; 1657,1060 -> 1797,1011
  (road city-loc-157 city-loc-17)
  (= (road-length city-loc-157 city-loc-17) 15)
  ; 1797,1011 -> 1657,1060
  (road city-loc-17 city-loc-157)
  (= (road-length city-loc-17 city-loc-157) 15)
  ; 1657,1060 -> 1549,1173
  (road city-loc-157 city-loc-36)
  (= (road-length city-loc-157 city-loc-36) 16)
  ; 1549,1173 -> 1657,1060
  (road city-loc-36 city-loc-157)
  (= (road-length city-loc-36 city-loc-157) 16)
  ; 1657,1060 -> 1571,925
  (road city-loc-157 city-loc-44)
  (= (road-length city-loc-157 city-loc-44) 16)
  ; 1571,925 -> 1657,1060
  (road city-loc-44 city-loc-157)
  (= (road-length city-loc-44 city-loc-157) 16)
  ; 1657,1060 -> 1768,1185
  (road city-loc-157 city-loc-50)
  (= (road-length city-loc-157 city-loc-50) 17)
  ; 1768,1185 -> 1657,1060
  (road city-loc-50 city-loc-157)
  (= (road-length city-loc-50 city-loc-157) 17)
  ; 1440,468 -> 1322,574
  (road city-loc-158 city-loc-63)
  (= (road-length city-loc-158 city-loc-63) 16)
  ; 1322,574 -> 1440,468
  (road city-loc-63 city-loc-158)
  (= (road-length city-loc-63 city-loc-158) 16)
  ; 1440,468 -> 1347,405
  (road city-loc-158 city-loc-73)
  (= (road-length city-loc-158 city-loc-73) 12)
  ; 1347,405 -> 1440,468
  (road city-loc-73 city-loc-158)
  (= (road-length city-loc-73 city-loc-158) 12)
  ; 1440,468 -> 1519,343
  (road city-loc-158 city-loc-106)
  (= (road-length city-loc-158 city-loc-106) 15)
  ; 1519,343 -> 1440,468
  (road city-loc-106 city-loc-158)
  (= (road-length city-loc-106 city-loc-158) 15)
  ; 1440,468 -> 1541,472
  (road city-loc-158 city-loc-141)
  (= (road-length city-loc-158 city-loc-141) 11)
  ; 1541,472 -> 1440,468
  (road city-loc-141 city-loc-158)
  (= (road-length city-loc-141 city-loc-158) 11)
  ; 1691,1846 -> 1581,1971
  (road city-loc-160 city-loc-3)
  (= (road-length city-loc-160 city-loc-3) 17)
  ; 1581,1971 -> 1691,1846
  (road city-loc-3 city-loc-160)
  (= (road-length city-loc-3 city-loc-160) 17)
  ; 1691,1846 -> 1692,1997
  (road city-loc-160 city-loc-69)
  (= (road-length city-loc-160 city-loc-69) 16)
  ; 1692,1997 -> 1691,1846
  (road city-loc-69 city-loc-160)
  (= (road-length city-loc-69 city-loc-160) 16)
  ; 1691,1846 -> 1546,1773
  (road city-loc-160 city-loc-138)
  (= (road-length city-loc-160 city-loc-138) 17)
  ; 1546,1773 -> 1691,1846
  (road city-loc-138 city-loc-160)
  (= (road-length city-loc-138 city-loc-160) 17)
  ; 1421,2201 -> 1525,2195
  (road city-loc-161 city-loc-1)
  (= (road-length city-loc-161 city-loc-1) 11)
  ; 1525,2195 -> 1421,2201
  (road city-loc-1 city-loc-161)
  (= (road-length city-loc-1 city-loc-161) 11)
  ; 1161,946 -> 1061,936
  (road city-loc-162 city-loc-39)
  (= (road-length city-loc-162 city-loc-39) 10)
  ; 1061,936 -> 1161,946
  (road city-loc-39 city-loc-162)
  (= (road-length city-loc-39 city-loc-162) 10)
  ; 1161,946 -> 1237,845
  (road city-loc-162 city-loc-56)
  (= (road-length city-loc-162 city-loc-56) 13)
  ; 1237,845 -> 1161,946
  (road city-loc-56 city-loc-162)
  (= (road-length city-loc-56 city-loc-162) 13)
  ; 1161,946 -> 1098,1073
  (road city-loc-162 city-loc-126)
  (= (road-length city-loc-162 city-loc-126) 15)
  ; 1098,1073 -> 1161,946
  (road city-loc-126 city-loc-162)
  (= (road-length city-loc-126 city-loc-162) 15)
  ; 480,983 -> 452,1143
  (road city-loc-163 city-loc-60)
  (= (road-length city-loc-163 city-loc-60) 17)
  ; 452,1143 -> 480,983
  (road city-loc-60 city-loc-163)
  (= (road-length city-loc-60 city-loc-163) 17)
  ; 480,983 -> 367,1083
  (road city-loc-163 city-loc-66)
  (= (road-length city-loc-163 city-loc-66) 16)
  ; 367,1083 -> 480,983
  (road city-loc-66 city-loc-163)
  (= (road-length city-loc-66 city-loc-163) 16)
  ; 480,983 -> 519,863
  (road city-loc-163 city-loc-144)
  (= (road-length city-loc-163 city-loc-144) 13)
  ; 519,863 -> 480,983
  (road city-loc-144 city-loc-163)
  (= (road-length city-loc-144 city-loc-163) 13)
  ; 1810,1512 -> 1766,1613
  (road city-loc-165 city-loc-102)
  (= (road-length city-loc-165 city-loc-102) 11)
  ; 1766,1613 -> 1810,1512
  (road city-loc-102 city-loc-165)
  (= (road-length city-loc-102 city-loc-165) 11)
  ; 584,2246 -> 468,2164
  (road city-loc-166 city-loc-40)
  (= (road-length city-loc-166 city-loc-40) 15)
  ; 468,2164 -> 584,2246
  (road city-loc-40 city-loc-166)
  (= (road-length city-loc-40 city-loc-166) 15)
  ; 584,2246 -> 708,2157
  (road city-loc-166 city-loc-107)
  (= (road-length city-loc-166 city-loc-107) 16)
  ; 708,2157 -> 584,2246
  (road city-loc-107 city-loc-166)
  (= (road-length city-loc-107 city-loc-166) 16)
  ; 1788,1804 -> 1913,1819
  (road city-loc-167 city-loc-115)
  (= (road-length city-loc-167 city-loc-115) 13)
  ; 1913,1819 -> 1788,1804
  (road city-loc-115 city-loc-167)
  (= (road-length city-loc-115 city-loc-167) 13)
  ; 1788,1804 -> 1691,1846
  (road city-loc-167 city-loc-160)
  (= (road-length city-loc-167 city-loc-160) 11)
  ; 1691,1846 -> 1788,1804
  (road city-loc-160 city-loc-167)
  (= (road-length city-loc-160 city-loc-167) 11)
  ; 1358,732 -> 1472,710
  (road city-loc-168 city-loc-53)
  (= (road-length city-loc-168 city-loc-53) 12)
  ; 1472,710 -> 1358,732
  (road city-loc-53 city-loc-168)
  (= (road-length city-loc-53 city-loc-168) 12)
  ; 1358,732 -> 1237,845
  (road city-loc-168 city-loc-56)
  (= (road-length city-loc-168 city-loc-56) 17)
  ; 1237,845 -> 1358,732
  (road city-loc-56 city-loc-168)
  (= (road-length city-loc-56 city-loc-168) 17)
  ; 1358,732 -> 1439,815
  (road city-loc-168 city-loc-58)
  (= (road-length city-loc-168 city-loc-58) 12)
  ; 1439,815 -> 1358,732
  (road city-loc-58 city-loc-168)
  (= (road-length city-loc-58 city-loc-168) 12)
  ; 1358,732 -> 1322,574
  (road city-loc-168 city-loc-63)
  (= (road-length city-loc-168 city-loc-63) 17)
  ; 1322,574 -> 1358,732
  (road city-loc-63 city-loc-168)
  (= (road-length city-loc-63 city-loc-168) 17)
  ; 1654,2199 -> 1525,2195
  (road city-loc-169 city-loc-1)
  (= (road-length city-loc-169 city-loc-1) 13)
  ; 1525,2195 -> 1654,2199
  (road city-loc-1 city-loc-169)
  (= (road-length city-loc-1 city-loc-169) 13)
  ; 1654,2199 -> 1586,2106
  (road city-loc-169 city-loc-150)
  (= (road-length city-loc-169 city-loc-150) 12)
  ; 1586,2106 -> 1654,2199
  (road city-loc-150 city-loc-169)
  (= (road-length city-loc-150 city-loc-169) 12)
  ; 895,1271 -> 757,1301
  (road city-loc-170 city-loc-21)
  (= (road-length city-loc-170 city-loc-21) 15)
  ; 757,1301 -> 895,1271
  (road city-loc-21 city-loc-170)
  (= (road-length city-loc-21 city-loc-170) 15)
  ; 895,1271 -> 1006,1371
  (road city-loc-170 city-loc-76)
  (= (road-length city-loc-170 city-loc-76) 15)
  ; 1006,1371 -> 895,1271
  (road city-loc-76 city-loc-170)
  (= (road-length city-loc-76 city-loc-170) 15)
  ; 895,1271 -> 933,1142
  (road city-loc-170 city-loc-121)
  (= (road-length city-loc-170 city-loc-121) 14)
  ; 933,1142 -> 895,1271
  (road city-loc-121 city-loc-170)
  (= (road-length city-loc-121 city-loc-170) 14)
  ; 895,1271 -> 773,1164
  (road city-loc-170 city-loc-122)
  (= (road-length city-loc-170 city-loc-122) 17)
  ; 773,1164 -> 895,1271
  (road city-loc-122 city-loc-170)
  (= (road-length city-loc-122 city-loc-170) 17)
  ; 1287,1013 -> 1420,1065
  (road city-loc-172 city-loc-99)
  (= (road-length city-loc-172 city-loc-99) 15)
  ; 1420,1065 -> 1287,1013
  (road city-loc-99 city-loc-172)
  (= (road-length city-loc-99 city-loc-172) 15)
  ; 1287,1013 -> 1305,1141
  (road city-loc-172 city-loc-128)
  (= (road-length city-loc-172 city-loc-128) 13)
  ; 1305,1141 -> 1287,1013
  (road city-loc-128 city-loc-172)
  (= (road-length city-loc-128 city-loc-172) 13)
  ; 1287,1013 -> 1161,946
  (road city-loc-172 city-loc-162)
  (= (road-length city-loc-172 city-loc-162) 15)
  ; 1161,946 -> 1287,1013
  (road city-loc-162 city-loc-172)
  (= (road-length city-loc-162 city-loc-172) 15)
  ; 821,2129 -> 925,2086
  (road city-loc-173 city-loc-64)
  (= (road-length city-loc-173 city-loc-64) 12)
  ; 925,2086 -> 821,2129
  (road city-loc-64 city-loc-173)
  (= (road-length city-loc-64 city-loc-173) 12)
  ; 821,2129 -> 860,2235
  (road city-loc-173 city-loc-71)
  (= (road-length city-loc-173 city-loc-71) 12)
  ; 860,2235 -> 821,2129
  (road city-loc-71 city-loc-173)
  (= (road-length city-loc-71 city-loc-173) 12)
  ; 821,2129 -> 721,2047
  (road city-loc-173 city-loc-82)
  (= (road-length city-loc-173 city-loc-82) 13)
  ; 721,2047 -> 821,2129
  (road city-loc-82 city-loc-173)
  (= (road-length city-loc-82 city-loc-173) 13)
  ; 821,2129 -> 708,2157
  (road city-loc-173 city-loc-107)
  (= (road-length city-loc-173 city-loc-107) 12)
  ; 708,2157 -> 821,2129
  (road city-loc-107 city-loc-173)
  (= (road-length city-loc-107 city-loc-173) 12)
  ; 650,984 -> 780,1025
  (road city-loc-174 city-loc-134)
  (= (road-length city-loc-174 city-loc-134) 14)
  ; 780,1025 -> 650,984
  (road city-loc-134 city-loc-174)
  (= (road-length city-loc-134 city-loc-174) 14)
  ; 1644,1492 -> 1630,1351
  (road city-loc-175 city-loc-77)
  (= (road-length city-loc-175 city-loc-77) 15)
  ; 1630,1351 -> 1644,1492
  (road city-loc-77 city-loc-175)
  (= (road-length city-loc-77 city-loc-175) 15)
  ; 1644,1492 -> 1589,1620
  (road city-loc-175 city-loc-101)
  (= (road-length city-loc-175 city-loc-101) 14)
  ; 1589,1620 -> 1644,1492
  (road city-loc-101 city-loc-175)
  (= (road-length city-loc-101 city-loc-175) 14)
  ; 1644,1492 -> 1810,1512
  (road city-loc-175 city-loc-165)
  (= (road-length city-loc-175 city-loc-165) 17)
  ; 1810,1512 -> 1644,1492
  (road city-loc-165 city-loc-175)
  (= (road-length city-loc-165 city-loc-175) 17)
  ; 1959,1455 -> 2079,1519
  (road city-loc-176 city-loc-105)
  (= (road-length city-loc-176 city-loc-105) 14)
  ; 2079,1519 -> 1959,1455
  (road city-loc-105 city-loc-176)
  (= (road-length city-loc-105 city-loc-176) 14)
  ; 1959,1455 -> 1810,1512
  (road city-loc-176 city-loc-165)
  (= (road-length city-loc-176 city-loc-165) 16)
  ; 1810,1512 -> 1959,1455
  (road city-loc-165 city-loc-176)
  (= (road-length city-loc-165 city-loc-176) 16)
  ; 649,1707 -> 609,1610
  (road city-loc-177 city-loc-9)
  (= (road-length city-loc-177 city-loc-9) 11)
  ; 609,1610 -> 649,1707
  (road city-loc-9 city-loc-177)
  (= (road-length city-loc-9 city-loc-177) 11)
  ; 649,1707 -> 509,1661
  (road city-loc-177 city-loc-41)
  (= (road-length city-loc-177 city-loc-41) 15)
  ; 509,1661 -> 649,1707
  (road city-loc-41 city-loc-177)
  (= (road-length city-loc-41 city-loc-177) 15)
  ; 649,1707 -> 774,1684
  (road city-loc-177 city-loc-52)
  (= (road-length city-loc-177 city-loc-52) 13)
  ; 774,1684 -> 649,1707
  (road city-loc-52 city-loc-177)
  (= (road-length city-loc-52 city-loc-177) 13)
  ; 1190,470 -> 1057,496
  (road city-loc-178 city-loc-38)
  (= (road-length city-loc-178 city-loc-38) 14)
  ; 1057,496 -> 1190,470
  (road city-loc-38 city-loc-178)
  (= (road-length city-loc-38 city-loc-178) 14)
  ; 1190,470 -> 1167,361
  (road city-loc-178 city-loc-153)
  (= (road-length city-loc-178 city-loc-153) 12)
  ; 1167,361 -> 1190,470
  (road city-loc-153 city-loc-178)
  (= (road-length city-loc-153 city-loc-178) 12)
  ; 1302,144 -> 1331,266
  (road city-loc-180 city-loc-23)
  (= (road-length city-loc-180 city-loc-23) 13)
  ; 1331,266 -> 1302,144
  (road city-loc-23 city-loc-180)
  (= (road-length city-loc-23 city-loc-180) 13)
  ; 1302,144 -> 1226,63
  (road city-loc-180 city-loc-79)
  (= (road-length city-loc-180 city-loc-79) 12)
  ; 1226,63 -> 1302,144
  (road city-loc-79 city-loc-180)
  (= (road-length city-loc-79 city-loc-180) 12)
  ; 1302,144 -> 1215,201
  (road city-loc-180 city-loc-96)
  (= (road-length city-loc-180 city-loc-96) 11)
  ; 1215,201 -> 1302,144
  (road city-loc-96 city-loc-180)
  (= (road-length city-loc-96 city-loc-180) 11)
  ; 1865,1133 -> 1797,1011
  (road city-loc-181 city-loc-17)
  (= (road-length city-loc-181 city-loc-17) 14)
  ; 1797,1011 -> 1865,1133
  (road city-loc-17 city-loc-181)
  (= (road-length city-loc-17 city-loc-181) 14)
  ; 1865,1133 -> 1768,1185
  (road city-loc-181 city-loc-50)
  (= (road-length city-loc-181 city-loc-50) 11)
  ; 1768,1185 -> 1865,1133
  (road city-loc-50 city-loc-181)
  (= (road-length city-loc-50 city-loc-181) 11)
  ; 1865,1133 -> 1961,1030
  (road city-loc-181 city-loc-55)
  (= (road-length city-loc-181 city-loc-55) 15)
  ; 1961,1030 -> 1865,1133
  (road city-loc-55 city-loc-181)
  (= (road-length city-loc-55 city-loc-181) 15)
  ; 931,513 -> 907,355
  (road city-loc-182 city-loc-31)
  (= (road-length city-loc-182 city-loc-31) 16)
  ; 907,355 -> 931,513
  (road city-loc-31 city-loc-182)
  (= (road-length city-loc-31 city-loc-182) 16)
  ; 931,513 -> 1057,496
  (road city-loc-182 city-loc-38)
  (= (road-length city-loc-182 city-loc-38) 13)
  ; 1057,496 -> 931,513
  (road city-loc-38 city-loc-182)
  (= (road-length city-loc-38 city-loc-182) 13)
  ; 931,513 -> 818,503
  (road city-loc-182 city-loc-49)
  (= (road-length city-loc-182 city-loc-49) 12)
  ; 818,503 -> 931,513
  (road city-loc-49 city-loc-182)
  (= (road-length city-loc-49 city-loc-182) 12)
  ; 931,513 -> 1021,389
  (road city-loc-182 city-loc-119)
  (= (road-length city-loc-182 city-loc-119) 16)
  ; 1021,389 -> 931,513
  (road city-loc-119 city-loc-182)
  (= (road-length city-loc-119 city-loc-182) 16)
  ; 931,513 -> 821,625
  (road city-loc-182 city-loc-129)
  (= (road-length city-loc-182 city-loc-129) 16)
  ; 821,625 -> 931,513
  (road city-loc-129 city-loc-182)
  (= (road-length city-loc-129 city-loc-182) 16)
  ; 1873,2153 -> 1821,2048
  (road city-loc-183 city-loc-68)
  (= (road-length city-loc-183 city-loc-68) 12)
  ; 1821,2048 -> 1873,2153
  (road city-loc-68 city-loc-183)
  (= (road-length city-loc-68 city-loc-183) 12)
  ; 2144,1295 -> 2241,1258
  (road city-loc-184 city-loc-43)
  (= (road-length city-loc-184 city-loc-43) 11)
  ; 2241,1258 -> 2144,1295
  (road city-loc-43 city-loc-184)
  (= (road-length city-loc-43 city-loc-184) 11)
  ; 2039,702 -> 2162,630
  (road city-loc-185 city-loc-51)
  (= (road-length city-loc-185 city-loc-51) 15)
  ; 2162,630 -> 2039,702
  (road city-loc-51 city-loc-185)
  (= (road-length city-loc-51 city-loc-185) 15)
  ; 2039,702 -> 1991,790
  (road city-loc-185 city-loc-87)
  (= (road-length city-loc-185 city-loc-87) 10)
  ; 1991,790 -> 2039,702
  (road city-loc-87 city-loc-185)
  (= (road-length city-loc-87 city-loc-185) 10)
  ; 1710,220 -> 1688,371
  (road city-loc-186 city-loc-30)
  (= (road-length city-loc-186 city-loc-30) 16)
  ; 1688,371 -> 1710,220
  (road city-loc-30 city-loc-186)
  (= (road-length city-loc-30 city-loc-186) 16)
  ; 1710,220 -> 1787,326
  (road city-loc-186 city-loc-35)
  (= (road-length city-loc-186 city-loc-35) 14)
  ; 1787,326 -> 1710,220
  (road city-loc-35 city-loc-186)
  (= (road-length city-loc-35 city-loc-186) 14)
  ; 1710,220 -> 1618,141
  (road city-loc-186 city-loc-62)
  (= (road-length city-loc-186 city-loc-62) 13)
  ; 1618,141 -> 1710,220
  (road city-loc-62 city-loc-186)
  (= (road-length city-loc-62 city-loc-186) 13)
  ; 1710,220 -> 1820,108
  (road city-loc-186 city-loc-159)
  (= (road-length city-loc-186 city-loc-159) 16)
  ; 1820,108 -> 1710,220
  (road city-loc-159 city-loc-186)
  (= (road-length city-loc-159 city-loc-186) 16)
  ; 1578,587 -> 1596,702
  (road city-loc-187 city-loc-18)
  (= (road-length city-loc-187 city-loc-18) 12)
  ; 1596,702 -> 1578,587
  (road city-loc-18 city-loc-187)
  (= (road-length city-loc-18 city-loc-187) 12)
  ; 1578,587 -> 1472,710
  (road city-loc-187 city-loc-53)
  (= (road-length city-loc-187 city-loc-53) 17)
  ; 1472,710 -> 1578,587
  (road city-loc-53 city-loc-187)
  (= (road-length city-loc-53 city-loc-187) 17)
  ; 1578,587 -> 1730,604
  (road city-loc-187 city-loc-74)
  (= (road-length city-loc-187 city-loc-74) 16)
  ; 1730,604 -> 1578,587
  (road city-loc-74 city-loc-187)
  (= (road-length city-loc-74 city-loc-187) 16)
  ; 1578,587 -> 1541,472
  (road city-loc-187 city-loc-141)
  (= (road-length city-loc-187 city-loc-141) 13)
  ; 1541,472 -> 1578,587
  (road city-loc-141 city-loc-187)
  (= (road-length city-loc-141 city-loc-187) 13)
  ; 1983,592 -> 1936,452
  (road city-loc-188 city-loc-32)
  (= (road-length city-loc-188 city-loc-32) 15)
  ; 1936,452 -> 1983,592
  (road city-loc-32 city-loc-188)
  (= (road-length city-loc-32 city-loc-188) 15)
  ; 1983,592 -> 2039,702
  (road city-loc-188 city-loc-185)
  (= (road-length city-loc-188 city-loc-185) 13)
  ; 2039,702 -> 1983,592
  (road city-loc-185 city-loc-188)
  (= (road-length city-loc-185 city-loc-188) 13)
  ; 1068,754 -> 941,725
  (road city-loc-189 city-loc-67)
  (= (road-length city-loc-189 city-loc-67) 13)
  ; 941,725 -> 1068,754
  (road city-loc-67 city-loc-189)
  (= (road-length city-loc-67 city-loc-189) 13)
  ; 1068,754 -> 1153,664
  (road city-loc-189 city-loc-89)
  (= (road-length city-loc-189 city-loc-89) 13)
  ; 1153,664 -> 1068,754
  (road city-loc-89 city-loc-189)
  (= (road-length city-loc-89 city-loc-189) 13)
  ; 1068,754 -> 960,880
  (road city-loc-189 city-loc-112)
  (= (road-length city-loc-189 city-loc-112) 17)
  ; 960,880 -> 1068,754
  (road city-loc-112 city-loc-189)
  (= (road-length city-loc-112 city-loc-189) 17)
  ; 1285,2173 -> 1150,2100
  (road city-loc-190 city-loc-54)
  (= (road-length city-loc-190 city-loc-54) 16)
  ; 1150,2100 -> 1285,2173
  (road city-loc-54 city-loc-190)
  (= (road-length city-loc-54 city-loc-190) 16)
  ; 1285,2173 -> 1421,2201
  (road city-loc-190 city-loc-161)
  (= (road-length city-loc-190 city-loc-161) 14)
  ; 1421,2201 -> 1285,2173
  (road city-loc-161 city-loc-190)
  (= (road-length city-loc-161 city-loc-190) 14)
  ; 291,710 -> 328,846
  (road city-loc-191 city-loc-95)
  (= (road-length city-loc-191 city-loc-95) 15)
  ; 328,846 -> 291,710
  (road city-loc-95 city-loc-191)
  (= (road-length city-loc-95 city-loc-191) 15)
  ; 291,710 -> 408,702
  (road city-loc-191 city-loc-108)
  (= (road-length city-loc-191 city-loc-108) 12)
  ; 408,702 -> 291,710
  (road city-loc-108 city-loc-191)
  (= (road-length city-loc-108 city-loc-191) 12)
  ; 291,710 -> 394,603
  (road city-loc-191 city-loc-142)
  (= (road-length city-loc-191 city-loc-142) 15)
  ; 394,603 -> 291,710
  (road city-loc-142 city-loc-191)
  (= (road-length city-loc-142 city-loc-191) 15)
  ; 323,254 -> 274,100
  (road city-loc-192 city-loc-15)
  (= (road-length city-loc-192 city-loc-15) 17)
  ; 274,100 -> 323,254
  (road city-loc-15 city-loc-192)
  (= (road-length city-loc-15 city-loc-192) 17)
  ; 323,254 -> 384,355
  (road city-loc-192 city-loc-85)
  (= (road-length city-loc-192 city-loc-85) 12)
  ; 384,355 -> 323,254
  (road city-loc-85 city-loc-192)
  (= (road-length city-loc-85 city-loc-192) 12)
  ; 323,254 -> 422,238
  (road city-loc-192 city-loc-100)
  (= (road-length city-loc-192 city-loc-100) 10)
  ; 422,238 -> 323,254
  (road city-loc-100 city-loc-192)
  (= (road-length city-loc-100 city-loc-192) 10)
  ; 323,254 -> 169,308
  (road city-loc-192 city-loc-110)
  (= (road-length city-loc-192 city-loc-110) 17)
  ; 169,308 -> 323,254
  (road city-loc-110 city-loc-192)
  (= (road-length city-loc-110 city-loc-192) 17)
  ; 2215,181 -> 2163,72
  (road city-loc-193 city-loc-22)
  (= (road-length city-loc-193 city-loc-22) 13)
  ; 2163,72 -> 2215,181
  (road city-loc-22 city-loc-193)
  (= (road-length city-loc-22 city-loc-193) 13)
  ; 2215,181 -> 2152,287
  (road city-loc-193 city-loc-33)
  (= (road-length city-loc-193 city-loc-33) 13)
  ; 2152,287 -> 2215,181
  (road city-loc-33 city-loc-193)
  (= (road-length city-loc-33 city-loc-193) 13)
  ; 938,129 -> 1033,228
  (road city-loc-194 city-loc-148)
  (= (road-length city-loc-194 city-loc-148) 14)
  ; 1033,228 -> 938,129
  (road city-loc-148 city-loc-194)
  (= (road-length city-loc-148 city-loc-194) 14)
  ; 938,129 -> 998,27
  (road city-loc-194 city-loc-171)
  (= (road-length city-loc-194 city-loc-171) 12)
  ; 998,27 -> 938,129
  (road city-loc-171 city-loc-194)
  (= (road-length city-loc-171 city-loc-194) 12)
  ; 1054,651 -> 1057,496
  (road city-loc-195 city-loc-38)
  (= (road-length city-loc-195 city-loc-38) 16)
  ; 1057,496 -> 1054,651
  (road city-loc-38 city-loc-195)
  (= (road-length city-loc-38 city-loc-195) 16)
  ; 1054,651 -> 941,725
  (road city-loc-195 city-loc-67)
  (= (road-length city-loc-195 city-loc-67) 14)
  ; 941,725 -> 1054,651
  (road city-loc-67 city-loc-195)
  (= (road-length city-loc-67 city-loc-195) 14)
  ; 1054,651 -> 1153,664
  (road city-loc-195 city-loc-89)
  (= (road-length city-loc-195 city-loc-89) 10)
  ; 1153,664 -> 1054,651
  (road city-loc-89 city-loc-195)
  (= (road-length city-loc-89 city-loc-195) 10)
  ; 1054,651 -> 1068,754
  (road city-loc-195 city-loc-189)
  (= (road-length city-loc-195 city-loc-189) 11)
  ; 1068,754 -> 1054,651
  (road city-loc-189 city-loc-195)
  (= (road-length city-loc-189 city-loc-195) 11)
  ; 467,149 -> 608,133
  (road city-loc-196 city-loc-19)
  (= (road-length city-loc-196 city-loc-19) 15)
  ; 608,133 -> 467,149
  (road city-loc-19 city-loc-196)
  (= (road-length city-loc-19 city-loc-196) 15)
  ; 467,149 -> 545,244
  (road city-loc-196 city-loc-98)
  (= (road-length city-loc-196 city-loc-98) 13)
  ; 545,244 -> 467,149
  (road city-loc-98 city-loc-196)
  (= (road-length city-loc-98 city-loc-196) 13)
  ; 467,149 -> 422,238
  (road city-loc-196 city-loc-100)
  (= (road-length city-loc-196 city-loc-100) 10)
  ; 422,238 -> 467,149
  (road city-loc-100 city-loc-196)
  (= (road-length city-loc-100 city-loc-196) 10)
  ; 2245,367 -> 2152,287
  (road city-loc-197 city-loc-33)
  (= (road-length city-loc-197 city-loc-33) 13)
  ; 2152,287 -> 2245,367
  (road city-loc-33 city-loc-197)
  (= (road-length city-loc-33 city-loc-197) 13)
  ; 2245,367 -> 2146,421
  (road city-loc-197 city-loc-97)
  (= (road-length city-loc-197 city-loc-97) 12)
  ; 2146,421 -> 2245,367
  (road city-loc-97 city-loc-197)
  (= (road-length city-loc-97 city-loc-197) 12)
  ; 2245,367 -> 2210,525
  (road city-loc-197 city-loc-154)
  (= (road-length city-loc-197 city-loc-154) 17)
  ; 2210,525 -> 2245,367
  (road city-loc-154 city-loc-197)
  (= (road-length city-loc-154 city-loc-197) 17)
  ; 352,2026 -> 339,1890
  (road city-loc-198 city-loc-16)
  (= (road-length city-loc-198 city-loc-16) 14)
  ; 339,1890 -> 352,2026
  (road city-loc-16 city-loc-198)
  (= (road-length city-loc-16 city-loc-198) 14)
  ; 1906,39 -> 1820,108
  (road city-loc-199 city-loc-159)
  (= (road-length city-loc-199 city-loc-159) 11)
  ; 1820,108 -> 1906,39
  (road city-loc-159 city-loc-199)
  (= (road-length city-loc-159 city-loc-199) 11)
  ; 2027,1772 -> 2024,1881
  (road city-loc-200 city-loc-61)
  (= (road-length city-loc-200 city-loc-61) 11)
  ; 2024,1881 -> 2027,1772
  (road city-loc-61 city-loc-200)
  (= (road-length city-loc-61 city-loc-200) 11)
  ; 2027,1772 -> 2031,1622
  (road city-loc-200 city-loc-80)
  (= (road-length city-loc-200 city-loc-80) 15)
  ; 2031,1622 -> 2027,1772
  (road city-loc-80 city-loc-200)
  (= (road-length city-loc-80 city-loc-200) 15)
  ; 2027,1772 -> 1913,1819
  (road city-loc-200 city-loc-115)
  (= (road-length city-loc-200 city-loc-115) 13)
  ; 1913,1819 -> 2027,1772
  (road city-loc-115 city-loc-200)
  (= (road-length city-loc-115 city-loc-200) 13)
  ; 1263,1971 -> 1415,2013
  (road city-loc-201 city-loc-27)
  (= (road-length city-loc-201 city-loc-27) 16)
  ; 1415,2013 -> 1263,1971
  (road city-loc-27 city-loc-201)
  (= (road-length city-loc-27 city-loc-201) 16)
  ; 1263,1971 -> 1362,1893
  (road city-loc-201 city-loc-90)
  (= (road-length city-loc-201 city-loc-90) 13)
  ; 1362,1893 -> 1263,1971
  (road city-loc-90 city-loc-201)
  (= (road-length city-loc-90 city-loc-201) 13)
  ; 1058,1167 -> 1126,1270
  (road city-loc-202 city-loc-29)
  (= (road-length city-loc-202 city-loc-29) 13)
  ; 1126,1270 -> 1058,1167
  (road city-loc-29 city-loc-202)
  (= (road-length city-loc-29 city-loc-202) 13)
  ; 1058,1167 -> 933,1142
  (road city-loc-202 city-loc-121)
  (= (road-length city-loc-202 city-loc-121) 13)
  ; 933,1142 -> 1058,1167
  (road city-loc-121 city-loc-202)
  (= (road-length city-loc-121 city-loc-202) 13)
  ; 1058,1167 -> 1098,1073
  (road city-loc-202 city-loc-126)
  (= (road-length city-loc-202 city-loc-126) 11)
  ; 1098,1073 -> 1058,1167
  (road city-loc-126 city-loc-202)
  (= (road-length city-loc-126 city-loc-202) 11)
  ; 13,1807 -> 147,1776
  (road city-loc-203 city-loc-117)
  (= (road-length city-loc-203 city-loc-117) 14)
  ; 147,1776 -> 13,1807
  (road city-loc-117 city-loc-203)
  (= (road-length city-loc-117 city-loc-203) 14)
  ; 828,262 -> 907,355
  (road city-loc-204 city-loc-31)
  (= (road-length city-loc-204 city-loc-31) 13)
  ; 907,355 -> 828,262
  (road city-loc-31 city-loc-204)
  (= (road-length city-loc-31 city-loc-204) 13)
  ; 828,262 -> 758,176
  (road city-loc-204 city-loc-57)
  (= (road-length city-loc-204 city-loc-57) 12)
  ; 758,176 -> 828,262
  (road city-loc-57 city-loc-204)
  (= (road-length city-loc-57 city-loc-204) 12)
  ; 953,612 -> 1057,496
  (road city-loc-205 city-loc-38)
  (= (road-length city-loc-205 city-loc-38) 16)
  ; 1057,496 -> 953,612
  (road city-loc-38 city-loc-205)
  (= (road-length city-loc-38 city-loc-205) 16)
  ; 953,612 -> 941,725
  (road city-loc-205 city-loc-67)
  (= (road-length city-loc-205 city-loc-67) 12)
  ; 941,725 -> 953,612
  (road city-loc-67 city-loc-205)
  (= (road-length city-loc-67 city-loc-205) 12)
  ; 953,612 -> 821,625
  (road city-loc-205 city-loc-129)
  (= (road-length city-loc-205 city-loc-129) 14)
  ; 821,625 -> 953,612
  (road city-loc-129 city-loc-205)
  (= (road-length city-loc-129 city-loc-205) 14)
  ; 953,612 -> 931,513
  (road city-loc-205 city-loc-182)
  (= (road-length city-loc-205 city-loc-182) 11)
  ; 931,513 -> 953,612
  (road city-loc-182 city-loc-205)
  (= (road-length city-loc-182 city-loc-205) 11)
  ; 953,612 -> 1054,651
  (road city-loc-205 city-loc-195)
  (= (road-length city-loc-205 city-loc-195) 11)
  ; 1054,651 -> 953,612
  (road city-loc-195 city-loc-205)
  (= (road-length city-loc-195 city-loc-205) 11)
  ; 494,1942 -> 612,1893
  (road city-loc-206 city-loc-12)
  (= (road-length city-loc-206 city-loc-12) 13)
  ; 612,1893 -> 494,1942
  (road city-loc-12 city-loc-206)
  (= (road-length city-loc-12 city-loc-206) 13)
  ; 494,1942 -> 339,1890
  (road city-loc-206 city-loc-16)
  (= (road-length city-loc-206 city-loc-16) 17)
  ; 339,1890 -> 494,1942
  (road city-loc-16 city-loc-206)
  (= (road-length city-loc-16 city-loc-206) 17)
  ; 494,1942 -> 519,1818
  (road city-loc-206 city-loc-92)
  (= (road-length city-loc-206 city-loc-92) 13)
  ; 519,1818 -> 494,1942
  (road city-loc-92 city-loc-206)
  (= (road-length city-loc-92 city-loc-206) 13)
  ; 494,1942 -> 567,2035
  (road city-loc-206 city-loc-104)
  (= (road-length city-loc-206 city-loc-104) 12)
  ; 567,2035 -> 494,1942
  (road city-loc-104 city-loc-206)
  (= (road-length city-loc-104 city-loc-206) 12)
  ; 494,1942 -> 352,2026
  (road city-loc-206 city-loc-198)
  (= (road-length city-loc-206 city-loc-198) 17)
  ; 352,2026 -> 494,1942
  (road city-loc-198 city-loc-206)
  (= (road-length city-loc-198 city-loc-206) 17)
  ; 375,2220 -> 468,2164
  (road city-loc-207 city-loc-40)
  (= (road-length city-loc-207 city-loc-40) 11)
  ; 468,2164 -> 375,2220
  (road city-loc-40 city-loc-207)
  (= (road-length city-loc-40 city-loc-207) 11)
  ; 2076,2216 -> 2229,2170
  (road city-loc-208 city-loc-26)
  (= (road-length city-loc-208 city-loc-26) 16)
  ; 2229,2170 -> 2076,2216
  (road city-loc-26 city-loc-208)
  (= (road-length city-loc-26 city-loc-208) 16)
  ; 2076,2216 -> 2044,2086
  (road city-loc-208 city-loc-164)
  (= (road-length city-loc-208 city-loc-164) 14)
  ; 2044,2086 -> 2076,2216
  (road city-loc-164 city-loc-208)
  (= (road-length city-loc-164 city-loc-208) 14)
  ; 1973,918 -> 2120,888
  (road city-loc-209 city-loc-8)
  (= (road-length city-loc-209 city-loc-8) 15)
  ; 2120,888 -> 1973,918
  (road city-loc-8 city-loc-209)
  (= (road-length city-loc-8 city-loc-209) 15)
  ; 1973,918 -> 1961,1030
  (road city-loc-209 city-loc-55)
  (= (road-length city-loc-209 city-loc-55) 12)
  ; 1961,1030 -> 1973,918
  (road city-loc-55 city-loc-209)
  (= (road-length city-loc-55 city-loc-209) 12)
  ; 1973,918 -> 1991,790
  (road city-loc-209 city-loc-87)
  (= (road-length city-loc-209 city-loc-87) 13)
  ; 1991,790 -> 1973,918
  (road city-loc-87 city-loc-209)
  (= (road-length city-loc-87 city-loc-209) 13)
  ; 1973,918 -> 1864,931
  (road city-loc-209 city-loc-136)
  (= (road-length city-loc-209 city-loc-136) 11)
  ; 1864,931 -> 1973,918
  (road city-loc-136 city-loc-209)
  (= (road-length city-loc-136 city-loc-209) 11)
  ; 169,488 -> 269,498
  (road city-loc-210 city-loc-42)
  (= (road-length city-loc-210 city-loc-42) 10)
  ; 269,498 -> 169,488
  (road city-loc-42 city-loc-210)
  (= (road-length city-loc-42 city-loc-210) 10)
  ; 169,488 -> 144,612
  (road city-loc-210 city-loc-103)
  (= (road-length city-loc-210 city-loc-103) 13)
  ; 144,612 -> 169,488
  (road city-loc-103 city-loc-210)
  (= (road-length city-loc-103 city-loc-210) 13)
  ; 169,488 -> 66,445
  (road city-loc-210 city-loc-123)
  (= (road-length city-loc-210 city-loc-123) 12)
  ; 66,445 -> 169,488
  (road city-loc-123 city-loc-210)
  (= (road-length city-loc-123 city-loc-210) 12)
  ; 6,2163 -> 142,2083
  (road city-loc-211 city-loc-109)
  (= (road-length city-loc-211 city-loc-109) 16)
  ; 142,2083 -> 6,2163
  (road city-loc-109 city-loc-211)
  (= (road-length city-loc-109 city-loc-211) 16)
  ; 6,2163 -> 157,2226
  (road city-loc-211 city-loc-132)
  (= (road-length city-loc-211 city-loc-132) 17)
  ; 157,2226 -> 6,2163
  (road city-loc-132 city-loc-211)
  (= (road-length city-loc-132 city-loc-211) 17)
  ; 2077,187 -> 2163,72
  (road city-loc-212 city-loc-22)
  (= (road-length city-loc-212 city-loc-22) 15)
  ; 2163,72 -> 2077,187
  (road city-loc-22 city-loc-212)
  (= (road-length city-loc-22 city-loc-212) 15)
  ; 2077,187 -> 2152,287
  (road city-loc-212 city-loc-33)
  (= (road-length city-loc-212 city-loc-33) 13)
  ; 2152,287 -> 2077,187
  (road city-loc-33 city-loc-212)
  (= (road-length city-loc-33 city-loc-212) 13)
  ; 2077,187 -> 2037,289
  (road city-loc-212 city-loc-135)
  (= (road-length city-loc-212 city-loc-135) 11)
  ; 2037,289 -> 2077,187
  (road city-loc-135 city-loc-212)
  (= (road-length city-loc-135 city-loc-212) 11)
  ; 2077,187 -> 2215,181
  (road city-loc-212 city-loc-193)
  (= (road-length city-loc-212 city-loc-193) 14)
  ; 2215,181 -> 2077,187
  (road city-loc-193 city-loc-212)
  (= (road-length city-loc-193 city-loc-212) 14)
  ; 135,1161 -> 179,1055
  (road city-loc-213 city-loc-75)
  (= (road-length city-loc-213 city-loc-75) 12)
  ; 179,1055 -> 135,1161
  (road city-loc-75 city-loc-213)
  (= (road-length city-loc-75 city-loc-213) 12)
  ; 135,1161 -> 12,1149
  (road city-loc-213 city-loc-91)
  (= (road-length city-loc-213 city-loc-91) 13)
  ; 12,1149 -> 135,1161
  (road city-loc-91 city-loc-213)
  (= (road-length city-loc-91 city-loc-213) 13)
  ; 434,1594 -> 509,1661
  (road city-loc-214 city-loc-41)
  (= (road-length city-loc-214 city-loc-41) 11)
  ; 509,1661 -> 434,1594
  (road city-loc-41 city-loc-214)
  (= (road-length city-loc-41 city-loc-214) 11)
  ; 434,1594 -> 547,1528
  (road city-loc-214 city-loc-47)
  (= (road-length city-loc-214 city-loc-47) 14)
  ; 547,1528 -> 434,1594
  (road city-loc-47 city-loc-214)
  (= (road-length city-loc-47 city-loc-214) 14)
  ; 434,1594 -> 412,1460
  (road city-loc-214 city-loc-94)
  (= (road-length city-loc-214 city-loc-94) 14)
  ; 412,1460 -> 434,1594
  (road city-loc-94 city-loc-214)
  (= (road-length city-loc-94 city-loc-214) 14)
  ; 434,1594 -> 355,1672
  (road city-loc-214 city-loc-137)
  (= (road-length city-loc-214 city-loc-137) 12)
  ; 355,1672 -> 434,1594
  (road city-loc-137 city-loc-214)
  (= (road-length city-loc-137 city-loc-214) 12)
  ; 434,1594 -> 332,1570
  (road city-loc-214 city-loc-143)
  (= (road-length city-loc-214 city-loc-143) 11)
  ; 332,1570 -> 434,1594
  (road city-loc-143 city-loc-214)
  (= (road-length city-loc-143 city-loc-214) 11)
  ; 328,1214 -> 452,1143
  (road city-loc-215 city-loc-60)
  (= (road-length city-loc-215 city-loc-60) 15)
  ; 452,1143 -> 328,1214
  (road city-loc-60 city-loc-215)
  (= (road-length city-loc-60 city-loc-215) 15)
  ; 328,1214 -> 367,1083
  (road city-loc-215 city-loc-66)
  (= (road-length city-loc-215 city-loc-66) 14)
  ; 367,1083 -> 328,1214
  (road city-loc-66 city-loc-215)
  (= (road-length city-loc-66 city-loc-215) 14)
  ; 328,1214 -> 257,1323
  (road city-loc-215 city-loc-179)
  (= (road-length city-loc-215 city-loc-179) 13)
  ; 257,1323 -> 328,1214
  (road city-loc-179 city-loc-215)
  (= (road-length city-loc-179 city-loc-215) 13)
  ; 2173,2037 -> 2229,2170
  (road city-loc-216 city-loc-26)
  (= (road-length city-loc-216 city-loc-26) 15)
  ; 2229,2170 -> 2173,2037
  (road city-loc-26 city-loc-216)
  (= (road-length city-loc-26 city-loc-216) 15)
  ; 2173,2037 -> 2204,1906
  (road city-loc-216 city-loc-37)
  (= (road-length city-loc-216 city-loc-37) 14)
  ; 2204,1906 -> 2173,2037
  (road city-loc-37 city-loc-216)
  (= (road-length city-loc-37 city-loc-216) 14)
  ; 2173,2037 -> 2044,2086
  (road city-loc-216 city-loc-164)
  (= (road-length city-loc-216 city-loc-164) 14)
  ; 2044,2086 -> 2173,2037
  (road city-loc-164 city-loc-216)
  (= (road-length city-loc-164 city-loc-216) 14)
  ; 2071,539 -> 1936,452
  (road city-loc-217 city-loc-32)
  (= (road-length city-loc-217 city-loc-32) 17)
  ; 1936,452 -> 2071,539
  (road city-loc-32 city-loc-217)
  (= (road-length city-loc-32 city-loc-217) 17)
  ; 2071,539 -> 2162,630
  (road city-loc-217 city-loc-51)
  (= (road-length city-loc-217 city-loc-51) 13)
  ; 2162,630 -> 2071,539
  (road city-loc-51 city-loc-217)
  (= (road-length city-loc-51 city-loc-217) 13)
  ; 2071,539 -> 2146,421
  (road city-loc-217 city-loc-97)
  (= (road-length city-loc-217 city-loc-97) 14)
  ; 2146,421 -> 2071,539
  (road city-loc-97 city-loc-217)
  (= (road-length city-loc-97 city-loc-217) 14)
  ; 2071,539 -> 2210,525
  (road city-loc-217 city-loc-154)
  (= (road-length city-loc-217 city-loc-154) 14)
  ; 2210,525 -> 2071,539
  (road city-loc-154 city-loc-217)
  (= (road-length city-loc-154 city-loc-217) 14)
  ; 2071,539 -> 2039,702
  (road city-loc-217 city-loc-185)
  (= (road-length city-loc-217 city-loc-185) 17)
  ; 2039,702 -> 2071,539
  (road city-loc-185 city-loc-217)
  (= (road-length city-loc-185 city-loc-217) 17)
  ; 2071,539 -> 1983,592
  (road city-loc-217 city-loc-188)
  (= (road-length city-loc-217 city-loc-188) 11)
  ; 1983,592 -> 2071,539
  (road city-loc-188 city-loc-217)
  (= (road-length city-loc-188 city-loc-217) 11)
  ; 2137,1702 -> 2031,1622
  (road city-loc-218 city-loc-80)
  (= (road-length city-loc-218 city-loc-80) 14)
  ; 2031,1622 -> 2137,1702
  (road city-loc-80 city-loc-218)
  (= (road-length city-loc-80 city-loc-218) 14)
  ; 2137,1702 -> 2238,1750
  (road city-loc-218 city-loc-83)
  (= (road-length city-loc-218 city-loc-83) 12)
  ; 2238,1750 -> 2137,1702
  (road city-loc-83 city-loc-218)
  (= (road-length city-loc-83 city-loc-218) 12)
  ; 2137,1702 -> 2027,1772
  (road city-loc-218 city-loc-200)
  (= (road-length city-loc-218 city-loc-200) 13)
  ; 2027,1772 -> 2137,1702
  (road city-loc-200 city-loc-218)
  (= (road-length city-loc-200 city-loc-218) 13)
  ; 2199,741 -> 2120,888
  (road city-loc-219 city-loc-8)
  (= (road-length city-loc-219 city-loc-8) 17)
  ; 2120,888 -> 2199,741
  (road city-loc-8 city-loc-219)
  (= (road-length city-loc-8 city-loc-219) 17)
  ; 2199,741 -> 2162,630
  (road city-loc-219 city-loc-51)
  (= (road-length city-loc-219 city-loc-51) 12)
  ; 2162,630 -> 2199,741
  (road city-loc-51 city-loc-219)
  (= (road-length city-loc-51 city-loc-219) 12)
  ; 2199,741 -> 2241,860
  (road city-loc-219 city-loc-127)
  (= (road-length city-loc-219 city-loc-127) 13)
  ; 2241,860 -> 2199,741
  (road city-loc-127 city-loc-219)
  (= (road-length city-loc-127 city-loc-219) 13)
  ; 2199,741 -> 2039,702
  (road city-loc-219 city-loc-185)
  (= (road-length city-loc-219 city-loc-185) 17)
  ; 2039,702 -> 2199,741
  (road city-loc-185 city-loc-219)
  (= (road-length city-loc-185 city-loc-219) 17)
  ; 62,125 -> 147,67
  (road city-loc-220 city-loc-4)
  (= (road-length city-loc-220 city-loc-4) 11)
  ; 147,67 -> 62,125
  (road city-loc-4 city-loc-220)
  (= (road-length city-loc-4 city-loc-220) 11)
  ; 62,125 -> 49,259
  (road city-loc-220 city-loc-14)
  (= (road-length city-loc-220 city-loc-14) 14)
  ; 49,259 -> 62,125
  (road city-loc-14 city-loc-220)
  (= (road-length city-loc-14 city-loc-220) 14)
  ; 1010,1807 -> 965,1710
  (road city-loc-221 city-loc-48)
  (= (road-length city-loc-221 city-loc-48) 11)
  ; 965,1710 -> 1010,1807
  (road city-loc-48 city-loc-221)
  (= (road-length city-loc-48 city-loc-221) 11)
  ; 1010,1807 -> 1122,1833
  (road city-loc-221 city-loc-78)
  (= (road-length city-loc-221 city-loc-78) 12)
  ; 1122,1833 -> 1010,1807
  (road city-loc-78 city-loc-221)
  (= (road-length city-loc-78 city-loc-221) 12)
  ; 1010,1807 -> 848,1842
  (road city-loc-221 city-loc-139)
  (= (road-length city-loc-221 city-loc-139) 17)
  ; 848,1842 -> 1010,1807
  (road city-loc-139 city-loc-221)
  (= (road-length city-loc-139 city-loc-221) 17)
  ; 944,1452 -> 827,1451
  (road city-loc-222 city-loc-34)
  (= (road-length city-loc-222 city-loc-34) 12)
  ; 827,1451 -> 944,1452
  (road city-loc-34 city-loc-222)
  (= (road-length city-loc-34 city-loc-222) 12)
  ; 944,1452 -> 1006,1371
  (road city-loc-222 city-loc-76)
  (= (road-length city-loc-222 city-loc-76) 11)
  ; 1006,1371 -> 944,1452
  (road city-loc-76 city-loc-222)
  (= (road-length city-loc-76 city-loc-222) 11)
  ; 1816,217 -> 1787,326
  (road city-loc-223 city-loc-35)
  (= (road-length city-loc-223 city-loc-35) 12)
  ; 1787,326 -> 1816,217
  (road city-loc-35 city-loc-223)
  (= (road-length city-loc-35 city-loc-223) 12)
  ; 1816,217 -> 1937,297
  (road city-loc-223 city-loc-149)
  (= (road-length city-loc-223 city-loc-149) 15)
  ; 1937,297 -> 1816,217
  (road city-loc-149 city-loc-223)
  (= (road-length city-loc-149 city-loc-223) 15)
  ; 1816,217 -> 1820,108
  (road city-loc-223 city-loc-159)
  (= (road-length city-loc-223 city-loc-159) 11)
  ; 1820,108 -> 1816,217
  (road city-loc-159 city-loc-223)
  (= (road-length city-loc-159 city-loc-223) 11)
  ; 1816,217 -> 1710,220
  (road city-loc-223 city-loc-186)
  (= (road-length city-loc-223 city-loc-186) 11)
  ; 1710,220 -> 1816,217
  (road city-loc-186 city-loc-223)
  (= (road-length city-loc-186 city-loc-223) 11)
  ; 371,1349 -> 412,1460
  (road city-loc-224 city-loc-94)
  (= (road-length city-loc-224 city-loc-94) 12)
  ; 412,1460 -> 371,1349
  (road city-loc-94 city-loc-224)
  (= (road-length city-loc-94 city-loc-224) 12)
  ; 371,1349 -> 257,1323
  (road city-loc-224 city-loc-179)
  (= (road-length city-loc-224 city-loc-179) 12)
  ; 257,1323 -> 371,1349
  (road city-loc-179 city-loc-224)
  (= (road-length city-loc-179 city-loc-224) 12)
  ; 371,1349 -> 328,1214
  (road city-loc-224 city-loc-215)
  (= (road-length city-loc-224 city-loc-215) 15)
  ; 328,1214 -> 371,1349
  (road city-loc-215 city-loc-224)
  (= (road-length city-loc-215 city-loc-224) 15)
  ; 403,481 -> 508,493
  (road city-loc-225 city-loc-7)
  (= (road-length city-loc-225 city-loc-7) 11)
  ; 508,493 -> 403,481
  (road city-loc-7 city-loc-225)
  (= (road-length city-loc-7 city-loc-225) 11)
  ; 403,481 -> 269,498
  (road city-loc-225 city-loc-42)
  (= (road-length city-loc-225 city-loc-42) 14)
  ; 269,498 -> 403,481
  (road city-loc-42 city-loc-225)
  (= (road-length city-loc-42 city-loc-225) 14)
  ; 403,481 -> 384,355
  (road city-loc-225 city-loc-85)
  (= (road-length city-loc-225 city-loc-85) 13)
  ; 384,355 -> 403,481
  (road city-loc-85 city-loc-225)
  (= (road-length city-loc-85 city-loc-225) 13)
  ; 403,481 -> 394,603
  (road city-loc-225 city-loc-142)
  (= (road-length city-loc-225 city-loc-142) 13)
  ; 394,603 -> 403,481
  (road city-loc-142 city-loc-225)
  (= (road-length city-loc-142 city-loc-225) 13)
  ; 830,772 -> 941,725
  (road city-loc-226 city-loc-67)
  (= (road-length city-loc-226 city-loc-67) 13)
  ; 941,725 -> 830,772
  (road city-loc-67 city-loc-226)
  (= (road-length city-loc-67 city-loc-226) 13)
  ; 830,772 -> 821,625
  (road city-loc-226 city-loc-129)
  (= (road-length city-loc-226 city-loc-129) 15)
  ; 821,625 -> 830,772
  (road city-loc-129 city-loc-226)
  (= (road-length city-loc-129 city-loc-226) 15)
  ; 830,772 -> 829,913
  (road city-loc-226 city-loc-140)
  (= (road-length city-loc-226 city-loc-140) 15)
  ; 829,913 -> 830,772
  (road city-loc-140 city-loc-226)
  (= (road-length city-loc-140 city-loc-226) 15)
  ; 830,772 -> 724,678
  (road city-loc-226 city-loc-147)
  (= (road-length city-loc-226 city-loc-147) 15)
  ; 724,678 -> 830,772
  (road city-loc-147 city-loc-226)
  (= (road-length city-loc-147 city-loc-226) 15)
  ; 740,853 -> 829,913
  (road city-loc-227 city-loc-140)
  (= (road-length city-loc-227 city-loc-140) 11)
  ; 829,913 -> 740,853
  (road city-loc-140 city-loc-227)
  (= (road-length city-loc-140 city-loc-227) 11)
  ; 740,853 -> 650,984
  (road city-loc-227 city-loc-174)
  (= (road-length city-loc-227 city-loc-174) 16)
  ; 650,984 -> 740,853
  (road city-loc-174 city-loc-227)
  (= (road-length city-loc-174 city-loc-227) 16)
  ; 740,853 -> 830,772
  (road city-loc-227 city-loc-226)
  (= (road-length city-loc-227 city-loc-226) 13)
  ; 830,772 -> 740,853
  (road city-loc-226 city-loc-227)
  (= (road-length city-loc-226 city-loc-227) 13)
  ; 2083,1178 -> 2144,1295
  (road city-loc-228 city-loc-184)
  (= (road-length city-loc-228 city-loc-184) 14)
  ; 2144,1295 -> 2083,1178
  (road city-loc-184 city-loc-228)
  (= (road-length city-loc-184 city-loc-228) 14)
  ; 1047,1956 -> 1122,1833
  (road city-loc-229 city-loc-78)
  (= (road-length city-loc-229 city-loc-78) 15)
  ; 1122,1833 -> 1047,1956
  (road city-loc-78 city-loc-229)
  (= (road-length city-loc-78 city-loc-229) 15)
  ; 1047,1956 -> 925,1961
  (road city-loc-229 city-loc-116)
  (= (road-length city-loc-229 city-loc-116) 13)
  ; 925,1961 -> 1047,1956
  (road city-loc-116 city-loc-229)
  (= (road-length city-loc-116 city-loc-229) 13)
  ; 1047,1956 -> 1010,1807
  (road city-loc-229 city-loc-221)
  (= (road-length city-loc-229 city-loc-221) 16)
  ; 1010,1807 -> 1047,1956
  (road city-loc-221 city-loc-229)
  (= (road-length city-loc-221 city-loc-229) 16)
  ; 1541,1414 -> 1630,1351
  (road city-loc-230 city-loc-77)
  (= (road-length city-loc-230 city-loc-77) 11)
  ; 1630,1351 -> 1541,1414
  (road city-loc-77 city-loc-230)
  (= (road-length city-loc-77 city-loc-230) 11)
  ; 1541,1414 -> 1410,1343
  (road city-loc-230 city-loc-124)
  (= (road-length city-loc-230 city-loc-124) 15)
  ; 1410,1343 -> 1541,1414
  (road city-loc-124 city-loc-230)
  (= (road-length city-loc-124 city-loc-230) 15)
  ; 1541,1414 -> 1644,1492
  (road city-loc-230 city-loc-175)
  (= (road-length city-loc-230 city-loc-175) 13)
  ; 1644,1492 -> 1541,1414
  (road city-loc-175 city-loc-230)
  (= (road-length city-loc-175 city-loc-230) 13)
  ; 628,814 -> 545,743
  (road city-loc-231 city-loc-111)
  (= (road-length city-loc-231 city-loc-111) 11)
  ; 545,743 -> 628,814
  (road city-loc-111 city-loc-231)
  (= (road-length city-loc-111 city-loc-231) 11)
  ; 628,814 -> 519,863
  (road city-loc-231 city-loc-144)
  (= (road-length city-loc-231 city-loc-144) 12)
  ; 519,863 -> 628,814
  (road city-loc-144 city-loc-231)
  (= (road-length city-loc-144 city-loc-231) 12)
  ; 628,814 -> 724,678
  (road city-loc-231 city-loc-147)
  (= (road-length city-loc-231 city-loc-147) 17)
  ; 724,678 -> 628,814
  (road city-loc-147 city-loc-231)
  (= (road-length city-loc-147 city-loc-231) 17)
  ; 628,814 -> 740,853
  (road city-loc-231 city-loc-227)
  (= (road-length city-loc-231 city-loc-227) 12)
  ; 740,853 -> 628,814
  (road city-loc-227 city-loc-231)
  (= (road-length city-loc-227 city-loc-231) 12)
  ; 661,1337 -> 757,1301
  (road city-loc-232 city-loc-21)
  (= (road-length city-loc-232 city-loc-21) 11)
  ; 757,1301 -> 661,1337
  (road city-loc-21 city-loc-232)
  (= (road-length city-loc-21 city-loc-232) 11)
  ; 661,1337 -> 540,1322
  (road city-loc-232 city-loc-24)
  (= (road-length city-loc-232 city-loc-24) 13)
  ; 540,1322 -> 661,1337
  (road city-loc-24 city-loc-232)
  (= (road-length city-loc-24 city-loc-232) 13)
  ; 661,1337 -> 654,1438
  (road city-loc-232 city-loc-130)
  (= (road-length city-loc-232 city-loc-130) 11)
  ; 654,1438 -> 661,1337
  (road city-loc-130 city-loc-232)
  (= (road-length city-loc-130 city-loc-232) 11)
  ; 33,9 -> 147,67
  (road city-loc-233 city-loc-4)
  (= (road-length city-loc-233 city-loc-4) 13)
  ; 147,67 -> 33,9
  (road city-loc-4 city-loc-233)
  (= (road-length city-loc-4 city-loc-233) 13)
  ; 33,9 -> 62,125
  (road city-loc-233 city-loc-220)
  (= (road-length city-loc-233 city-loc-220) 12)
  ; 62,125 -> 33,9
  (road city-loc-220 city-loc-233)
  (= (road-length city-loc-220 city-loc-233) 12)
  ; 1645,1216 -> 1549,1173
  (road city-loc-234 city-loc-36)
  (= (road-length city-loc-234 city-loc-36) 11)
  ; 1549,1173 -> 1645,1216
  (road city-loc-36 city-loc-234)
  (= (road-length city-loc-36 city-loc-234) 11)
  ; 1645,1216 -> 1768,1185
  (road city-loc-234 city-loc-50)
  (= (road-length city-loc-234 city-loc-50) 13)
  ; 1768,1185 -> 1645,1216
  (road city-loc-50 city-loc-234)
  (= (road-length city-loc-50 city-loc-234) 13)
  ; 1645,1216 -> 1630,1351
  (road city-loc-234 city-loc-77)
  (= (road-length city-loc-234 city-loc-77) 14)
  ; 1630,1351 -> 1645,1216
  (road city-loc-77 city-loc-234)
  (= (road-length city-loc-77 city-loc-234) 14)
  ; 1645,1216 -> 1657,1060
  (road city-loc-234 city-loc-157)
  (= (road-length city-loc-234 city-loc-157) 16)
  ; 1657,1060 -> 1645,1216
  (road city-loc-157 city-loc-234)
  (= (road-length city-loc-157 city-loc-234) 16)
  ; 226,212 -> 147,67
  (road city-loc-235 city-loc-4)
  (= (road-length city-loc-235 city-loc-4) 17)
  ; 147,67 -> 226,212
  (road city-loc-4 city-loc-235)
  (= (road-length city-loc-4 city-loc-235) 17)
  ; 226,212 -> 274,100
  (road city-loc-235 city-loc-15)
  (= (road-length city-loc-235 city-loc-15) 13)
  ; 274,100 -> 226,212
  (road city-loc-15 city-loc-235)
  (= (road-length city-loc-15 city-loc-235) 13)
  ; 226,212 -> 169,308
  (road city-loc-235 city-loc-110)
  (= (road-length city-loc-235 city-loc-110) 12)
  ; 169,308 -> 226,212
  (road city-loc-110 city-loc-235)
  (= (road-length city-loc-110 city-loc-235) 12)
  ; 226,212 -> 323,254
  (road city-loc-235 city-loc-192)
  (= (road-length city-loc-235 city-loc-192) 11)
  ; 323,254 -> 226,212
  (road city-loc-192 city-loc-235)
  (= (road-length city-loc-192 city-loc-235) 11)
  ; 1410,922 -> 1571,925
  (road city-loc-236 city-loc-44)
  (= (road-length city-loc-236 city-loc-44) 17)
  ; 1571,925 -> 1410,922
  (road city-loc-44 city-loc-236)
  (= (road-length city-loc-44 city-loc-236) 17)
  ; 1410,922 -> 1439,815
  (road city-loc-236 city-loc-58)
  (= (road-length city-loc-236 city-loc-58) 12)
  ; 1439,815 -> 1410,922
  (road city-loc-58 city-loc-236)
  (= (road-length city-loc-58 city-loc-236) 12)
  ; 1410,922 -> 1420,1065
  (road city-loc-236 city-loc-99)
  (= (road-length city-loc-236 city-loc-99) 15)
  ; 1420,1065 -> 1410,922
  (road city-loc-99 city-loc-236)
  (= (road-length city-loc-99 city-loc-236) 15)
  ; 1410,922 -> 1287,1013
  (road city-loc-236 city-loc-172)
  (= (road-length city-loc-236 city-loc-172) 16)
  ; 1287,1013 -> 1410,922
  (road city-loc-172 city-loc-236)
  (= (road-length city-loc-172 city-loc-236) 16)
  ; 907,1553 -> 1042,1595
  (road city-loc-237 city-loc-10)
  (= (road-length city-loc-237 city-loc-10) 15)
  ; 1042,1595 -> 907,1553
  (road city-loc-10 city-loc-237)
  (= (road-length city-loc-10 city-loc-237) 15)
  ; 907,1553 -> 827,1451
  (road city-loc-237 city-loc-34)
  (= (road-length city-loc-237 city-loc-34) 13)
  ; 827,1451 -> 907,1553
  (road city-loc-34 city-loc-237)
  (= (road-length city-loc-34 city-loc-237) 13)
  ; 907,1553 -> 965,1710
  (road city-loc-237 city-loc-48)
  (= (road-length city-loc-237 city-loc-48) 17)
  ; 965,1710 -> 907,1553
  (road city-loc-48 city-loc-237)
  (= (road-length city-loc-48 city-loc-237) 17)
  ; 907,1553 -> 807,1552
  (road city-loc-237 city-loc-88)
  (= (road-length city-loc-237 city-loc-88) 10)
  ; 807,1552 -> 907,1553
  (road city-loc-88 city-loc-237)
  (= (road-length city-loc-88 city-loc-237) 10)
  ; 907,1553 -> 944,1452
  (road city-loc-237 city-loc-222)
  (= (road-length city-loc-237 city-loc-222) 11)
  ; 944,1452 -> 907,1553
  (road city-loc-222 city-loc-237)
  (= (road-length city-loc-222 city-loc-237) 11)
  ; 2241,1372 -> 2207,1495
  (road city-loc-238 city-loc-28)
  (= (road-length city-loc-238 city-loc-28) 13)
  ; 2207,1495 -> 2241,1372
  (road city-loc-28 city-loc-238)
  (= (road-length city-loc-28 city-loc-238) 13)
  ; 2241,1372 -> 2241,1258
  (road city-loc-238 city-loc-43)
  (= (road-length city-loc-238 city-loc-43) 12)
  ; 2241,1258 -> 2241,1372
  (road city-loc-43 city-loc-238)
  (= (road-length city-loc-43 city-loc-238) 12)
  ; 2241,1372 -> 2144,1295
  (road city-loc-238 city-loc-184)
  (= (road-length city-loc-238 city-loc-184) 13)
  ; 2144,1295 -> 2241,1372
  (road city-loc-184 city-loc-238)
  (= (road-length city-loc-184 city-loc-238) 13)
  ; 1521,1023 -> 1549,1173
  (road city-loc-239 city-loc-36)
  (= (road-length city-loc-239 city-loc-36) 16)
  ; 1549,1173 -> 1521,1023
  (road city-loc-36 city-loc-239)
  (= (road-length city-loc-36 city-loc-239) 16)
  ; 1521,1023 -> 1571,925
  (road city-loc-239 city-loc-44)
  (= (road-length city-loc-239 city-loc-44) 11)
  ; 1571,925 -> 1521,1023
  (road city-loc-44 city-loc-239)
  (= (road-length city-loc-44 city-loc-239) 11)
  ; 1521,1023 -> 1420,1065
  (road city-loc-239 city-loc-99)
  (= (road-length city-loc-239 city-loc-99) 11)
  ; 1420,1065 -> 1521,1023
  (road city-loc-99 city-loc-239)
  (= (road-length city-loc-99 city-loc-239) 11)
  ; 1521,1023 -> 1657,1060
  (road city-loc-239 city-loc-157)
  (= (road-length city-loc-239 city-loc-157) 15)
  ; 1657,1060 -> 1521,1023
  (road city-loc-157 city-loc-239)
  (= (road-length city-loc-157 city-loc-239) 15)
  ; 1521,1023 -> 1410,922
  (road city-loc-239 city-loc-236)
  (= (road-length city-loc-239 city-loc-236) 15)
  ; 1410,922 -> 1521,1023
  (road city-loc-236 city-loc-239)
  (= (road-length city-loc-236 city-loc-239) 15)
  ; 1773,781 -> 1682,876
  (road city-loc-240 city-loc-120)
  (= (road-length city-loc-240 city-loc-120) 14)
  ; 1682,876 -> 1773,781
  (road city-loc-120 city-loc-240)
  (= (road-length city-loc-120 city-loc-240) 14)
  ; 1773,781 -> 1697,710
  (road city-loc-240 city-loc-155)
  (= (road-length city-loc-240 city-loc-155) 11)
  ; 1697,710 -> 1773,781
  (road city-loc-155 city-loc-240)
  (= (road-length city-loc-155 city-loc-240) 11)
  ; 1477,584 -> 1472,710
  (road city-loc-241 city-loc-53)
  (= (road-length city-loc-241 city-loc-53) 13)
  ; 1472,710 -> 1477,584
  (road city-loc-53 city-loc-241)
  (= (road-length city-loc-53 city-loc-241) 13)
  ; 1477,584 -> 1322,574
  (road city-loc-241 city-loc-63)
  (= (road-length city-loc-241 city-loc-63) 16)
  ; 1322,574 -> 1477,584
  (road city-loc-63 city-loc-241)
  (= (road-length city-loc-63 city-loc-241) 16)
  ; 1477,584 -> 1541,472
  (road city-loc-241 city-loc-141)
  (= (road-length city-loc-241 city-loc-141) 13)
  ; 1541,472 -> 1477,584
  (road city-loc-141 city-loc-241)
  (= (road-length city-loc-141 city-loc-241) 13)
  ; 1477,584 -> 1440,468
  (road city-loc-241 city-loc-158)
  (= (road-length city-loc-241 city-loc-158) 13)
  ; 1440,468 -> 1477,584
  (road city-loc-158 city-loc-241)
  (= (road-length city-loc-158 city-loc-241) 13)
  ; 1477,584 -> 1578,587
  (road city-loc-241 city-loc-187)
  (= (road-length city-loc-241 city-loc-187) 11)
  ; 1578,587 -> 1477,584
  (road city-loc-187 city-loc-241)
  (= (road-length city-loc-187 city-loc-241) 11)
  ; 1898,826 -> 1991,790
  (road city-loc-242 city-loc-87)
  (= (road-length city-loc-242 city-loc-87) 10)
  ; 1991,790 -> 1898,826
  (road city-loc-87 city-loc-242)
  (= (road-length city-loc-87 city-loc-242) 10)
  ; 1898,826 -> 1864,931
  (road city-loc-242 city-loc-136)
  (= (road-length city-loc-242 city-loc-136) 11)
  ; 1864,931 -> 1898,826
  (road city-loc-136 city-loc-242)
  (= (road-length city-loc-136 city-loc-242) 11)
  ; 1898,826 -> 1973,918
  (road city-loc-242 city-loc-209)
  (= (road-length city-loc-242 city-loc-209) 12)
  ; 1973,918 -> 1898,826
  (road city-loc-209 city-loc-242)
  (= (road-length city-loc-209 city-loc-242) 12)
  ; 1898,826 -> 1773,781
  (road city-loc-242 city-loc-240)
  (= (road-length city-loc-242 city-loc-240) 14)
  ; 1773,781 -> 1898,826
  (road city-loc-240 city-loc-242)
  (= (road-length city-loc-240 city-loc-242) 14)
  ; 1768,2221 -> 1654,2199
  (road city-loc-243 city-loc-169)
  (= (road-length city-loc-243 city-loc-169) 12)
  ; 1654,2199 -> 1768,2221
  (road city-loc-169 city-loc-243)
  (= (road-length city-loc-169 city-loc-243) 12)
  ; 1768,2221 -> 1873,2153
  (road city-loc-243 city-loc-183)
  (= (road-length city-loc-243 city-loc-183) 13)
  ; 1873,2153 -> 1768,2221
  (road city-loc-183 city-loc-243)
  (= (road-length city-loc-183 city-loc-243) 13)
  ; 29,1337 -> 120,1442
  (road city-loc-244 city-loc-118)
  (= (road-length city-loc-244 city-loc-118) 14)
  ; 120,1442 -> 29,1337
  (road city-loc-118 city-loc-244)
  (= (road-length city-loc-118 city-loc-244) 14)
  ; 1695,19 -> 1618,141
  (road city-loc-245 city-loc-62)
  (= (road-length city-loc-245 city-loc-62) 15)
  ; 1618,141 -> 1695,19
  (road city-loc-62 city-loc-245)
  (= (road-length city-loc-62 city-loc-245) 15)
  ; 1695,19 -> 1820,108
  (road city-loc-245 city-loc-159)
  (= (road-length city-loc-245 city-loc-159) 16)
  ; 1820,108 -> 1695,19
  (road city-loc-159 city-loc-245)
  (= (road-length city-loc-159 city-loc-245) 16)
  ; 346,951 -> 367,1083
  (road city-loc-246 city-loc-66)
  (= (road-length city-loc-246 city-loc-66) 14)
  ; 367,1083 -> 346,951
  (road city-loc-66 city-loc-246)
  (= (road-length city-loc-66 city-loc-246) 14)
  ; 346,951 -> 328,846
  (road city-loc-246 city-loc-95)
  (= (road-length city-loc-246 city-loc-95) 11)
  ; 328,846 -> 346,951
  (road city-loc-95 city-loc-246)
  (= (road-length city-loc-95 city-loc-246) 11)
  ; 346,951 -> 480,983
  (road city-loc-246 city-loc-163)
  (= (road-length city-loc-246 city-loc-163) 14)
  ; 480,983 -> 346,951
  (road city-loc-163 city-loc-246)
  (= (road-length city-loc-163 city-loc-246) 14)
  ; 1981,114 -> 1820,108
  (road city-loc-247 city-loc-159)
  (= (road-length city-loc-247 city-loc-159) 17)
  ; 1820,108 -> 1981,114
  (road city-loc-159 city-loc-247)
  (= (road-length city-loc-159 city-loc-247) 17)
  ; 1981,114 -> 1906,39
  (road city-loc-247 city-loc-199)
  (= (road-length city-loc-247 city-loc-199) 11)
  ; 1906,39 -> 1981,114
  (road city-loc-199 city-loc-247)
  (= (road-length city-loc-199 city-loc-247) 11)
  ; 1981,114 -> 2077,187
  (road city-loc-247 city-loc-212)
  (= (road-length city-loc-247 city-loc-212) 13)
  ; 2077,187 -> 1981,114
  (road city-loc-212 city-loc-247)
  (= (road-length city-loc-212 city-loc-247) 13)
  ; 1603,270 -> 1688,371
  (road city-loc-248 city-loc-30)
  (= (road-length city-loc-248 city-loc-30) 14)
  ; 1688,371 -> 1603,270
  (road city-loc-30 city-loc-248)
  (= (road-length city-loc-30 city-loc-248) 14)
  ; 1603,270 -> 1618,141
  (road city-loc-248 city-loc-62)
  (= (road-length city-loc-248 city-loc-62) 13)
  ; 1618,141 -> 1603,270
  (road city-loc-62 city-loc-248)
  (= (road-length city-loc-62 city-loc-248) 13)
  ; 1603,270 -> 1474,176
  (road city-loc-248 city-loc-70)
  (= (road-length city-loc-248 city-loc-70) 16)
  ; 1474,176 -> 1603,270
  (road city-loc-70 city-loc-248)
  (= (road-length city-loc-70 city-loc-248) 16)
  ; 1603,270 -> 1519,343
  (road city-loc-248 city-loc-106)
  (= (road-length city-loc-248 city-loc-106) 12)
  ; 1519,343 -> 1603,270
  (road city-loc-106 city-loc-248)
  (= (road-length city-loc-106 city-loc-248) 12)
  ; 1603,270 -> 1710,220
  (road city-loc-248 city-loc-186)
  (= (road-length city-loc-248 city-loc-186) 12)
  ; 1710,220 -> 1603,270
  (road city-loc-186 city-loc-248)
  (= (road-length city-loc-186 city-loc-248) 12)
  ; 41,1934 -> 186,1942
  (road city-loc-249 city-loc-114)
  (= (road-length city-loc-249 city-loc-114) 15)
  ; 186,1942 -> 41,1934
  (road city-loc-114 city-loc-249)
  (= (road-length city-loc-114 city-loc-249) 15)
  ; 41,1934 -> 13,1807
  (road city-loc-249 city-loc-203)
  (= (road-length city-loc-249 city-loc-203) 13)
  ; 13,1807 -> 41,1934
  (road city-loc-203 city-loc-249)
  (= (road-length city-loc-203 city-loc-249) 13)
  ; 1294,1347 -> 1144,1420
  (road city-loc-250 city-loc-13)
  (= (road-length city-loc-250 city-loc-13) 17)
  ; 1144,1420 -> 1294,1347
  (road city-loc-13 city-loc-250)
  (= (road-length city-loc-13 city-loc-250) 17)
  ; 1294,1347 -> 1255,1252
  (road city-loc-250 city-loc-65)
  (= (road-length city-loc-250 city-loc-65) 11)
  ; 1255,1252 -> 1294,1347
  (road city-loc-65 city-loc-250)
  (= (road-length city-loc-65 city-loc-250) 11)
  ; 1294,1347 -> 1410,1343
  (road city-loc-250 city-loc-124)
  (= (road-length city-loc-250 city-loc-124) 12)
  ; 1410,1343 -> 1294,1347
  (road city-loc-124 city-loc-250)
  (= (road-length city-loc-124 city-loc-250) 12)
  ; 669,52 -> 608,133
  (road city-loc-251 city-loc-19)
  (= (road-length city-loc-251 city-loc-19) 11)
  ; 608,133 -> 669,52
  (road city-loc-19 city-loc-251)
  (= (road-length city-loc-19 city-loc-251) 11)
  ; 669,52 -> 758,176
  (road city-loc-251 city-loc-57)
  (= (road-length city-loc-251 city-loc-57) 16)
  ; 758,176 -> 669,52
  (road city-loc-57 city-loc-251)
  (= (road-length city-loc-57 city-loc-251) 16)
  ; 671,1166 -> 757,1301
  (road city-loc-252 city-loc-21)
  (= (road-length city-loc-252 city-loc-21) 16)
  ; 757,1301 -> 671,1166
  (road city-loc-21 city-loc-252)
  (= (road-length city-loc-21 city-loc-252) 16)
  ; 671,1166 -> 773,1164
  (road city-loc-252 city-loc-122)
  (= (road-length city-loc-252 city-loc-122) 11)
  ; 773,1164 -> 671,1166
  (road city-loc-122 city-loc-252)
  (= (road-length city-loc-122 city-loc-252) 11)
  ; 239,2157 -> 142,2083
  (road city-loc-253 city-loc-109)
  (= (road-length city-loc-253 city-loc-109) 13)
  ; 142,2083 -> 239,2157
  (road city-loc-109 city-loc-253)
  (= (road-length city-loc-109 city-loc-253) 13)
  ; 239,2157 -> 157,2226
  (road city-loc-253 city-loc-132)
  (= (road-length city-loc-253 city-loc-132) 11)
  ; 157,2226 -> 239,2157
  (road city-loc-132 city-loc-253)
  (= (road-length city-loc-132 city-loc-253) 11)
  ; 239,2157 -> 375,2220
  (road city-loc-253 city-loc-207)
  (= (road-length city-loc-253 city-loc-207) 15)
  ; 375,2220 -> 239,2157
  (road city-loc-207 city-loc-253)
  (= (road-length city-loc-207 city-loc-253) 15)
  ; 1951,1956 -> 2024,1881
  (road city-loc-254 city-loc-61)
  (= (road-length city-loc-254 city-loc-61) 11)
  ; 2024,1881 -> 1951,1956
  (road city-loc-61 city-loc-254)
  (= (road-length city-loc-61 city-loc-254) 11)
  ; 1951,1956 -> 1821,2048
  (road city-loc-254 city-loc-68)
  (= (road-length city-loc-254 city-loc-68) 16)
  ; 1821,2048 -> 1951,1956
  (road city-loc-68 city-loc-254)
  (= (road-length city-loc-68 city-loc-254) 16)
  ; 1951,1956 -> 1913,1819
  (road city-loc-254 city-loc-115)
  (= (road-length city-loc-254 city-loc-115) 15)
  ; 1913,1819 -> 1951,1956
  (road city-loc-115 city-loc-254)
  (= (road-length city-loc-115 city-loc-254) 15)
  ; 1951,1956 -> 2044,2086
  (road city-loc-254 city-loc-164)
  (= (road-length city-loc-254 city-loc-164) 16)
  ; 2044,2086 -> 1951,1956
  (road city-loc-164 city-loc-254)
  (= (road-length city-loc-164 city-loc-254) 16)
  ; 550,380 -> 508,493
  (road city-loc-255 city-loc-7)
  (= (road-length city-loc-255 city-loc-7) 13)
  ; 508,493 -> 550,380
  (road city-loc-7 city-loc-255)
  (= (road-length city-loc-7 city-loc-255) 13)
  ; 550,380 -> 545,244
  (road city-loc-255 city-loc-98)
  (= (road-length city-loc-255 city-loc-98) 14)
  ; 545,244 -> 550,380
  (road city-loc-98 city-loc-255)
  (= (road-length city-loc-98 city-loc-255) 14)
  ; 550,380 -> 633,324
  (road city-loc-255 city-loc-151)
  (= (road-length city-loc-255 city-loc-151) 10)
  ; 633,324 -> 550,380
  (road city-loc-151 city-loc-255)
  (= (road-length city-loc-151 city-loc-255) 10)
  ; 1741,478 -> 1688,371
  (road city-loc-256 city-loc-30)
  (= (road-length city-loc-256 city-loc-30) 12)
  ; 1688,371 -> 1741,478
  (road city-loc-30 city-loc-256)
  (= (road-length city-loc-30 city-loc-256) 12)
  ; 1741,478 -> 1787,326
  (road city-loc-256 city-loc-35)
  (= (road-length city-loc-256 city-loc-35) 16)
  ; 1787,326 -> 1741,478
  (road city-loc-35 city-loc-256)
  (= (road-length city-loc-35 city-loc-256) 16)
  ; 1741,478 -> 1730,604
  (road city-loc-256 city-loc-74)
  (= (road-length city-loc-256 city-loc-74) 13)
  ; 1730,604 -> 1741,478
  (road city-loc-74 city-loc-256)
  (= (road-length city-loc-74 city-loc-256) 13)
  ; 2174,1014 -> 2120,888
  (road city-loc-257 city-loc-8)
  (= (road-length city-loc-257 city-loc-8) 14)
  ; 2120,888 -> 2174,1014
  (road city-loc-8 city-loc-257)
  (= (road-length city-loc-8 city-loc-257) 14)
  ; 2174,1014 -> 2235,1097
  (road city-loc-257 city-loc-146)
  (= (road-length city-loc-257 city-loc-146) 11)
  ; 2235,1097 -> 2174,1014
  (road city-loc-146 city-loc-257)
  (= (road-length city-loc-146 city-loc-257) 11)
  ; 843,29 -> 998,27
  (road city-loc-258 city-loc-171)
  (= (road-length city-loc-258 city-loc-171) 16)
  ; 998,27 -> 843,29
  (road city-loc-171 city-loc-258)
  (= (road-length city-loc-171 city-loc-258) 16)
  ; 843,29 -> 938,129
  (road city-loc-258 city-loc-194)
  (= (road-length city-loc-258 city-loc-194) 14)
  ; 938,129 -> 843,29
  (road city-loc-194 city-loc-258)
  (= (road-length city-loc-194 city-loc-258) 14)
  ; 1915,1674 -> 2031,1622
  (road city-loc-259 city-loc-80)
  (= (road-length city-loc-259 city-loc-80) 13)
  ; 2031,1622 -> 1915,1674
  (road city-loc-80 city-loc-259)
  (= (road-length city-loc-80 city-loc-259) 13)
  ; 1915,1674 -> 1766,1613
  (road city-loc-259 city-loc-102)
  (= (road-length city-loc-259 city-loc-102) 17)
  ; 1766,1613 -> 1915,1674
  (road city-loc-102 city-loc-259)
  (= (road-length city-loc-102 city-loc-259) 17)
  ; 1915,1674 -> 1913,1819
  (road city-loc-259 city-loc-115)
  (= (road-length city-loc-259 city-loc-115) 15)
  ; 1913,1819 -> 1915,1674
  (road city-loc-115 city-loc-259)
  (= (road-length city-loc-115 city-loc-259) 15)
  ; 1915,1674 -> 2027,1772
  (road city-loc-259 city-loc-200)
  (= (road-length city-loc-259 city-loc-200) 15)
  ; 2027,1772 -> 1915,1674
  (road city-loc-200 city-loc-259)
  (= (road-length city-loc-200 city-loc-259) 15)
  ; 3,530 -> 144,612
  (road city-loc-260 city-loc-103)
  (= (road-length city-loc-260 city-loc-103) 17)
  ; 144,612 -> 3,530
  (road city-loc-103 city-loc-260)
  (= (road-length city-loc-103 city-loc-260) 17)
  ; 3,530 -> 66,445
  (road city-loc-260 city-loc-123)
  (= (road-length city-loc-260 city-loc-123) 11)
  ; 66,445 -> 3,530
  (road city-loc-123 city-loc-260)
  (= (road-length city-loc-123 city-loc-260) 11)
  ; 430,1248 -> 540,1322
  (road city-loc-261 city-loc-24)
  (= (road-length city-loc-261 city-loc-24) 14)
  ; 540,1322 -> 430,1248
  (road city-loc-24 city-loc-261)
  (= (road-length city-loc-24 city-loc-261) 14)
  ; 430,1248 -> 452,1143
  (road city-loc-261 city-loc-60)
  (= (road-length city-loc-261 city-loc-60) 11)
  ; 452,1143 -> 430,1248
  (road city-loc-60 city-loc-261)
  (= (road-length city-loc-60 city-loc-261) 11)
  ; 430,1248 -> 328,1214
  (road city-loc-261 city-loc-215)
  (= (road-length city-loc-261 city-loc-215) 11)
  ; 328,1214 -> 430,1248
  (road city-loc-215 city-loc-261)
  (= (road-length city-loc-215 city-loc-261) 11)
  ; 430,1248 -> 371,1349
  (road city-loc-261 city-loc-224)
  (= (road-length city-loc-261 city-loc-224) 12)
  ; 371,1349 -> 430,1248
  (road city-loc-224 city-loc-261)
  (= (road-length city-loc-224 city-loc-261) 12)
  ; 1795,0 -> 1820,108
  (road city-loc-262 city-loc-159)
  (= (road-length city-loc-262 city-loc-159) 12)
  ; 1820,108 -> 1795,0
  (road city-loc-159 city-loc-262)
  (= (road-length city-loc-159 city-loc-262) 12)
  ; 1795,0 -> 1906,39
  (road city-loc-262 city-loc-199)
  (= (road-length city-loc-262 city-loc-199) 12)
  ; 1906,39 -> 1795,0
  (road city-loc-199 city-loc-262)
  (= (road-length city-loc-199 city-loc-262) 12)
  ; 1795,0 -> 1695,19
  (road city-loc-262 city-loc-245)
  (= (road-length city-loc-262 city-loc-245) 11)
  ; 1695,19 -> 1795,0
  (road city-loc-245 city-loc-262)
  (= (road-length city-loc-245 city-loc-262) 11)
  ; 69,1681 -> 77,1572
  (road city-loc-263 city-loc-25)
  (= (road-length city-loc-263 city-loc-25) 11)
  ; 77,1572 -> 69,1681
  (road city-loc-25 city-loc-263)
  (= (road-length city-loc-25 city-loc-263) 11)
  ; 69,1681 -> 147,1776
  (road city-loc-263 city-loc-117)
  (= (road-length city-loc-263 city-loc-117) 13)
  ; 147,1776 -> 69,1681
  (road city-loc-117 city-loc-263)
  (= (road-length city-loc-117 city-loc-263) 13)
  ; 69,1681 -> 13,1807
  (road city-loc-263 city-loc-203)
  (= (road-length city-loc-263 city-loc-203) 14)
  ; 13,1807 -> 69,1681
  (road city-loc-203 city-loc-263)
  (= (road-length city-loc-203 city-loc-263) 14)
  ; 145,1307 -> 120,1442
  (road city-loc-264 city-loc-118)
  (= (road-length city-loc-264 city-loc-118) 14)
  ; 120,1442 -> 145,1307
  (road city-loc-118 city-loc-264)
  (= (road-length city-loc-118 city-loc-264) 14)
  ; 145,1307 -> 257,1323
  (road city-loc-264 city-loc-179)
  (= (road-length city-loc-264 city-loc-179) 12)
  ; 257,1323 -> 145,1307
  (road city-loc-179 city-loc-264)
  (= (road-length city-loc-179 city-loc-264) 12)
  ; 145,1307 -> 135,1161
  (road city-loc-264 city-loc-213)
  (= (road-length city-loc-264 city-loc-213) 15)
  ; 135,1161 -> 145,1307
  (road city-loc-213 city-loc-264)
  (= (road-length city-loc-213 city-loc-264) 15)
  ; 145,1307 -> 29,1337
  (road city-loc-264 city-loc-244)
  (= (road-length city-loc-264 city-loc-244) 12)
  ; 29,1337 -> 145,1307
  (road city-loc-244 city-loc-264)
  (= (road-length city-loc-244 city-loc-264) 12)
  ; 1899,721 -> 1991,790
  (road city-loc-265 city-loc-87)
  (= (road-length city-loc-265 city-loc-87) 12)
  ; 1991,790 -> 1899,721
  (road city-loc-87 city-loc-265)
  (= (road-length city-loc-87 city-loc-265) 12)
  ; 1899,721 -> 2039,702
  (road city-loc-265 city-loc-185)
  (= (road-length city-loc-265 city-loc-185) 15)
  ; 2039,702 -> 1899,721
  (road city-loc-185 city-loc-265)
  (= (road-length city-loc-185 city-loc-265) 15)
  ; 1899,721 -> 1983,592
  (road city-loc-265 city-loc-188)
  (= (road-length city-loc-265 city-loc-188) 16)
  ; 1983,592 -> 1899,721
  (road city-loc-188 city-loc-265)
  (= (road-length city-loc-188 city-loc-265) 16)
  ; 1899,721 -> 1773,781
  (road city-loc-265 city-loc-240)
  (= (road-length city-loc-265 city-loc-240) 14)
  ; 1773,781 -> 1899,721
  (road city-loc-240 city-loc-265)
  (= (road-length city-loc-240 city-loc-265) 14)
  ; 1899,721 -> 1898,826
  (road city-loc-265 city-loc-242)
  (= (road-length city-loc-265 city-loc-242) 11)
  ; 1898,826 -> 1899,721
  (road city-loc-242 city-loc-265)
  (= (road-length city-loc-242 city-loc-265) 11)
  ; 476,32 -> 608,133
  (road city-loc-266 city-loc-19)
  (= (road-length city-loc-266 city-loc-19) 17)
  ; 608,133 -> 476,32
  (road city-loc-19 city-loc-266)
  (= (road-length city-loc-19 city-loc-266) 17)
  ; 476,32 -> 467,149
  (road city-loc-266 city-loc-196)
  (= (road-length city-loc-266 city-loc-196) 12)
  ; 467,149 -> 476,32
  (road city-loc-196 city-loc-266)
  (= (road-length city-loc-196 city-loc-266) 12)
  ; 1274,1448 -> 1144,1420
  (road city-loc-267 city-loc-13)
  (= (road-length city-loc-267 city-loc-13) 14)
  ; 1144,1420 -> 1274,1448
  (road city-loc-13 city-loc-267)
  (= (road-length city-loc-13 city-loc-267) 14)
  ; 1274,1448 -> 1382,1518
  (road city-loc-267 city-loc-46)
  (= (road-length city-loc-267 city-loc-46) 13)
  ; 1382,1518 -> 1274,1448
  (road city-loc-46 city-loc-267)
  (= (road-length city-loc-46 city-loc-267) 13)
  ; 1274,1448 -> 1256,1573
  (road city-loc-267 city-loc-59)
  (= (road-length city-loc-267 city-loc-59) 13)
  ; 1256,1573 -> 1274,1448
  (road city-loc-59 city-loc-267)
  (= (road-length city-loc-59 city-loc-267) 13)
  ; 1274,1448 -> 1294,1347
  (road city-loc-267 city-loc-250)
  (= (road-length city-loc-267 city-loc-250) 11)
  ; 1294,1347 -> 1274,1448
  (road city-loc-250 city-loc-267)
  (= (road-length city-loc-250 city-loc-267) 11)
  ; 1789,1932 -> 1821,2048
  (road city-loc-268 city-loc-68)
  (= (road-length city-loc-268 city-loc-68) 12)
  ; 1821,2048 -> 1789,1932
  (road city-loc-68 city-loc-268)
  (= (road-length city-loc-68 city-loc-268) 12)
  ; 1789,1932 -> 1692,1997
  (road city-loc-268 city-loc-69)
  (= (road-length city-loc-268 city-loc-69) 12)
  ; 1692,1997 -> 1789,1932
  (road city-loc-69 city-loc-268)
  (= (road-length city-loc-69 city-loc-268) 12)
  ; 1789,1932 -> 1691,1846
  (road city-loc-268 city-loc-160)
  (= (road-length city-loc-268 city-loc-160) 13)
  ; 1691,1846 -> 1789,1932
  (road city-loc-160 city-loc-268)
  (= (road-length city-loc-160 city-loc-268) 13)
  ; 1789,1932 -> 1788,1804
  (road city-loc-268 city-loc-167)
  (= (road-length city-loc-268 city-loc-167) 13)
  ; 1788,1804 -> 1789,1932
  (road city-loc-167 city-loc-268)
  (= (road-length city-loc-167 city-loc-268) 13)
  ; 1789,1932 -> 1951,1956
  (road city-loc-268 city-loc-254)
  (= (road-length city-loc-268 city-loc-254) 17)
  ; 1951,1956 -> 1789,1932
  (road city-loc-254 city-loc-268)
  (= (road-length city-loc-254 city-loc-268) 17)
  ; 558,1103 -> 452,1143
  (road city-loc-269 city-loc-60)
  (= (road-length city-loc-269 city-loc-60) 12)
  ; 452,1143 -> 558,1103
  (road city-loc-60 city-loc-269)
  (= (road-length city-loc-60 city-loc-269) 12)
  ; 558,1103 -> 480,983
  (road city-loc-269 city-loc-163)
  (= (road-length city-loc-269 city-loc-163) 15)
  ; 480,983 -> 558,1103
  (road city-loc-163 city-loc-269)
  (= (road-length city-loc-163 city-loc-269) 15)
  ; 558,1103 -> 650,984
  (road city-loc-269 city-loc-174)
  (= (road-length city-loc-269 city-loc-174) 15)
  ; 650,984 -> 558,1103
  (road city-loc-174 city-loc-269)
  (= (road-length city-loc-174 city-loc-269) 15)
  ; 558,1103 -> 671,1166
  (road city-loc-269 city-loc-252)
  (= (road-length city-loc-269 city-loc-252) 13)
  ; 671,1166 -> 558,1103
  (road city-loc-252 city-loc-269)
  (= (road-length city-loc-252 city-loc-269) 13)
  (at package-1 city-loc-80)
  (at package-2 city-loc-155)
  (at package-3 city-loc-254)
  (at package-4 city-loc-247)
  (at package-5 city-loc-218)
  (at package-6 city-loc-101)
  (at package-7 city-loc-170)
  (at package-8 city-loc-207)
  (at package-9 city-loc-107)
  (at package-10 city-loc-115)
  (at package-11 city-loc-3)
  (at package-12 city-loc-225)
  (at package-13 city-loc-244)
  (at package-14 city-loc-83)
  (at package-15 city-loc-74)
  (at package-16 city-loc-105)
  (at package-17 city-loc-172)
  (at package-18 city-loc-7)
  (at package-19 city-loc-179)
  (at package-20 city-loc-234)
  (at package-21 city-loc-262)
  (at package-22 city-loc-88)
  (at package-23 city-loc-143)
  (at package-24 city-loc-239)
  (at package-25 city-loc-186)
  (at package-26 city-loc-167)
  (at package-27 city-loc-93)
  (at package-28 city-loc-184)
  (at package-29 city-loc-240)
  (at package-30 city-loc-230)
  (at package-31 city-loc-202)
  (at package-32 city-loc-127)
  (at package-33 city-loc-256)
  (at package-34 city-loc-109)
  (at package-35 city-loc-175)
  (at package-36 city-loc-42)
  (at package-37 city-loc-103)
  (at package-38 city-loc-265)
  (at package-39 city-loc-121)
  (at package-40 city-loc-110)
  (at package-41 city-loc-201)
  (at package-42 city-loc-215)
  (at package-43 city-loc-17)
  (at package-44 city-loc-224)
  (at package-45 city-loc-65)
  (at package-46 city-loc-159)
  (at package-47 city-loc-114)
  (at package-48 city-loc-131)
  (at package-49 city-loc-173)
  (at package-50 city-loc-56)
  (at package-51 city-loc-78)
  (at package-52 city-loc-59)
  (at package-53 city-loc-20)
  (at package-54 city-loc-160)
  (at package-55 city-loc-169)
  (at package-56 city-loc-149)
  (at package-57 city-loc-28)
  (at package-58 city-loc-42)
  (at package-59 city-loc-10)
  (at package-60 city-loc-242)
  (at package-61 city-loc-22)
  (at package-62 city-loc-47)
  (at package-63 city-loc-122)
  (at package-64 city-loc-176)
  (at package-65 city-loc-185)
  (at package-66 city-loc-211)
  (at package-67 city-loc-178)
  (at package-68 city-loc-89)
  (at package-69 city-loc-51)
  (at package-70 city-loc-160)
  (at package-71 city-loc-268)
  (at package-72 city-loc-107)
  (at package-73 city-loc-22)
  (at package-74 city-loc-87)
  (at package-75 city-loc-163)
  (at package-76 city-loc-117)
  (at package-77 city-loc-131)
  (at package-78 city-loc-66)
  (at package-79 city-loc-5)
  (at package-80 city-loc-86)
  (at package-81 city-loc-44)
  (at package-82 city-loc-83)
  (at package-83 city-loc-139)
  (at package-84 city-loc-193)
  (at package-85 city-loc-11)
  (at package-86 city-loc-86)
  (at package-87 city-loc-84)
  (at package-88 city-loc-90)
  (at package-89 city-loc-261)
  (at package-90 city-loc-232)
  (at package-91 city-loc-149)
  (at package-92 city-loc-204)
  (at package-93 city-loc-135)
  (at package-94 city-loc-72)
  (at package-95 city-loc-12)
  (at package-96 city-loc-215)
  (at package-97 city-loc-120)
  (at package-98 city-loc-181)
  (at package-99 city-loc-241)
  (at package-100 city-loc-202)
  (at package-101 city-loc-264)
  (at package-102 city-loc-162)
  (at package-103 city-loc-28)
  (at package-104 city-loc-205)
  (at package-105 city-loc-235)
  (at package-106 city-loc-41)
  (at package-107 city-loc-148)
  (at package-108 city-loc-111)
  (at package-109 city-loc-180)
  (at package-110 city-loc-151)
  (at package-111 city-loc-62)
  (at package-112 city-loc-199)
  (at package-113 city-loc-64)
  (at package-114 city-loc-154)
  (at package-115 city-loc-213)
  (at package-116 city-loc-20)
  (at package-117 city-loc-123)
  (at package-118 city-loc-26)
  (at package-119 city-loc-148)
  (at package-120 city-loc-2)
  (at package-121 city-loc-7)
  (at package-122 city-loc-146)
  (at package-123 city-loc-119)
  (at package-124 city-loc-217)
  (at package-125 city-loc-201)
  (at package-126 city-loc-148)
  (at package-127 city-loc-36)
  (at package-128 city-loc-152)
  (at package-129 city-loc-193)
  (at package-130 city-loc-228)
  (at package-131 city-loc-147)
  (at package-132 city-loc-187)
  (at package-133 city-loc-47)
  (at package-134 city-loc-188)
  (at package-135 city-loc-69)
  (at package-136 city-loc-11)
  (at package-137 city-loc-194)
  (at package-138 city-loc-41)
  (at package-139 city-loc-182)
  (at package-140 city-loc-69)
  (at package-141 city-loc-262)
  (at package-142 city-loc-57)
  (at package-143 city-loc-237)
  (at package-144 city-loc-90)
  (at package-145 city-loc-266)
  (at package-146 city-loc-40)
  (at package-147 city-loc-79)
  (at package-148 city-loc-212)
  (at package-149 city-loc-164)
  (at package-150 city-loc-201)
  (at package-151 city-loc-134)
  (at package-152 city-loc-126)
  (at package-153 city-loc-170)
  (at package-154 city-loc-41)
  (at package-155 city-loc-242)
  (at package-156 city-loc-111)
  (at package-157 city-loc-258)
  (at package-158 city-loc-170)
  (at package-159 city-loc-134)
  (at package-160 city-loc-62)
  (at package-161 city-loc-110)
  (at package-162 city-loc-99)
  (at package-163 city-loc-154)
  (at package-164 city-loc-46)
  (at package-165 city-loc-4)
  (at package-166 city-loc-27)
  (at package-167 city-loc-133)
  (at package-168 city-loc-199)
  (at package-169 city-loc-167)
  (at package-170 city-loc-236)
  (at package-171 city-loc-196)
  (at package-172 city-loc-9)
  (at package-173 city-loc-118)
  (at package-174 city-loc-138)
  (at package-175 city-loc-226)
  (at package-176 city-loc-76)
  (at package-177 city-loc-212)
  (at package-178 city-loc-248)
  (at package-179 city-loc-147)
  (at package-180 city-loc-178)
  (at package-181 city-loc-206)
  (at package-182 city-loc-111)
  (at package-183 city-loc-257)
  (at package-184 city-loc-164)
  (at package-185 city-loc-145)
  (at package-186 city-loc-134)
  (at package-187 city-loc-258)
  (at package-188 city-loc-239)
  (at package-189 city-loc-243)
  (at package-190 city-loc-201)
  (at package-191 city-loc-59)
  (at package-192 city-loc-68)
  (at package-193 city-loc-202)
  (at package-194 city-loc-69)
  (at package-195 city-loc-210)
  (at package-196 city-loc-195)
  (at package-197 city-loc-92)
  (at package-198 city-loc-34)
  (at package-199 city-loc-211)
  (at package-200 city-loc-226)
  (at package-201 city-loc-3)
  (at package-202 city-loc-141)
  (at package-203 city-loc-252)
  (at package-204 city-loc-24)
  (at package-205 city-loc-69)
  (at package-206 city-loc-94)
  (at package-207 city-loc-251)
  (at package-208 city-loc-235)
  (at package-209 city-loc-5)
  (at package-210 city-loc-132)
  (at package-211 city-loc-119)
  (at package-212 city-loc-32)
  (at package-213 city-loc-102)
  (at package-214 city-loc-164)
  (at package-215 city-loc-118)
  (at package-216 city-loc-27)
  (at package-217 city-loc-247)
  (at package-218 city-loc-231)
  (at package-219 city-loc-230)
  (at package-220 city-loc-22)
  (at package-221 city-loc-177)
  (at package-222 city-loc-185)
  (at package-223 city-loc-172)
  (at package-224 city-loc-80)
  (at package-225 city-loc-90)
  (at package-226 city-loc-97)
  (at package-227 city-loc-110)
  (at package-228 city-loc-104)
  (at package-229 city-loc-57)
  (at package-230 city-loc-152)
  (at package-231 city-loc-69)
  (at package-232 city-loc-187)
  (at package-233 city-loc-169)
  (at package-234 city-loc-145)
  (at package-235 city-loc-191)
  (at package-236 city-loc-57)
  (at package-237 city-loc-97)
  (at package-238 city-loc-55)
  (at package-239 city-loc-143)
  (at package-240 city-loc-84)
  (at package-241 city-loc-95)
  (at package-242 city-loc-242)
  (at package-243 city-loc-251)
  (at package-244 city-loc-100)
  (at package-245 city-loc-201)
  (at package-246 city-loc-266)
  (at package-247 city-loc-15)
  (at package-248 city-loc-229)
  (at package-249 city-loc-45)
  (at package-250 city-loc-78)
  (at package-251 city-loc-77)
  (at package-252 city-loc-219)
  (at package-253 city-loc-209)
  (at package-254 city-loc-156)
  (at package-255 city-loc-184)
  (at package-256 city-loc-3)
  (at package-257 city-loc-42)
  (at package-258 city-loc-46)
  (at package-259 city-loc-186)
  (at package-260 city-loc-209)
  (at package-261 city-loc-94)
  (at package-262 city-loc-200)
  (at package-263 city-loc-99)
  (at package-264 city-loc-88)
  (at package-265 city-loc-207)
  (at package-266 city-loc-145)
  (at package-267 city-loc-204)
  (at package-268 city-loc-180)
  (at package-269 city-loc-203)
  (at truck-1 city-loc-128)
  (capacity truck-1 capacity-2)
  (at truck-2 city-loc-232)
  (capacity truck-2 capacity-4)
  (at truck-3 city-loc-40)
  (capacity truck-3 capacity-3)
  (at truck-4 city-loc-219)
  (capacity truck-4 capacity-3)
  (at truck-5 city-loc-243)
  (capacity truck-5 capacity-4)
  (at truck-6 city-loc-216)
  (capacity truck-6 capacity-2)
  (at truck-7 city-loc-156)
  (capacity truck-7 capacity-3)
  (at truck-8 city-loc-70)
  (capacity truck-8 capacity-4)
  (at truck-9 city-loc-219)
  (capacity truck-9 capacity-4)
  (at truck-10 city-loc-94)
  (capacity truck-10 capacity-2)
  (at truck-11 city-loc-177)
  (capacity truck-11 capacity-4)
  (at truck-12 city-loc-217)
  (capacity truck-12 capacity-2)
  (at truck-13 city-loc-141)
  (capacity truck-13 capacity-2)
  (at truck-14 city-loc-207)
  (capacity truck-14 capacity-2)
  (at truck-15 city-loc-164)
  (capacity truck-15 capacity-3)
 )
 (:goal (and
  (at package-1 city-loc-50)
  (at package-2 city-loc-43)
  (at package-3 city-loc-132)
  (at package-4 city-loc-96)
  (at package-5 city-loc-232)
  (at package-6 city-loc-199)
  (at package-7 city-loc-61)
  (at package-8 city-loc-18)
  (at package-9 city-loc-83)
  (at package-10 city-loc-63)
  (at package-11 city-loc-208)
  (at package-12 city-loc-82)
  (at package-13 city-loc-186)
  (at package-14 city-loc-49)
  (at package-15 city-loc-5)
  (at package-16 city-loc-240)
  (at package-17 city-loc-61)
  (at package-18 city-loc-200)
  (at package-19 city-loc-138)
  (at package-20 city-loc-33)
  (at package-21 city-loc-52)
  (at package-22 city-loc-104)
  (at package-23 city-loc-186)
  (at package-24 city-loc-121)
  (at package-25 city-loc-98)
  (at package-26 city-loc-215)
  (at package-27 city-loc-186)
  (at package-28 city-loc-89)
  (at package-29 city-loc-141)
  (at package-30 city-loc-219)
  (at package-31 city-loc-264)
  (at package-32 city-loc-59)
  (at package-33 city-loc-217)
  (at package-34 city-loc-206)
  (at package-35 city-loc-138)
  (at package-36 city-loc-158)
  (at package-37 city-loc-241)
  (at package-38 city-loc-114)
  (at package-39 city-loc-187)
  (at package-40 city-loc-210)
  (at package-41 city-loc-65)
  (at package-42 city-loc-145)
  (at package-43 city-loc-198)
  (at package-44 city-loc-67)
  (at package-45 city-loc-213)
  (at package-46 city-loc-96)
  (at package-47 city-loc-239)
  (at package-48 city-loc-144)
  (at package-49 city-loc-262)
  (at package-50 city-loc-109)
  (at package-51 city-loc-71)
  (at package-52 city-loc-222)
  (at package-53 city-loc-180)
  (at package-54 city-loc-224)
  (at package-55 city-loc-184)
  (at package-56 city-loc-6)
  (at package-57 city-loc-227)
  (at package-58 city-loc-260)
  (at package-59 city-loc-1)
  (at package-60 city-loc-100)
  (at package-61 city-loc-69)
  (at package-62 city-loc-123)
  (at package-63 city-loc-27)
  (at package-64 city-loc-181)
  (at package-65 city-loc-46)
  (at package-66 city-loc-134)
  (at package-67 city-loc-37)
  (at package-68 city-loc-60)
  (at package-69 city-loc-118)
  (at package-70 city-loc-21)
  (at package-71 city-loc-191)
  (at package-72 city-loc-253)
  (at package-73 city-loc-42)
  (at package-74 city-loc-42)
  (at package-75 city-loc-63)
  (at package-76 city-loc-96)
  (at package-77 city-loc-235)
  (at package-78 city-loc-95)
  (at package-79 city-loc-113)
  (at package-80 city-loc-145)
  (at package-81 city-loc-266)
  (at package-82 city-loc-14)
  (at package-83 city-loc-60)
  (at package-84 city-loc-259)
  (at package-85 city-loc-115)
  (at package-86 city-loc-123)
  (at package-87 city-loc-263)
  (at package-88 city-loc-94)
  (at package-89 city-loc-268)
  (at package-90 city-loc-48)
  (at package-91 city-loc-64)
  (at package-92 city-loc-20)
  (at package-93 city-loc-27)
  (at package-94 city-loc-259)
  (at package-95 city-loc-90)
  (at package-96 city-loc-28)
  (at package-97 city-loc-170)
  (at package-98 city-loc-240)
  (at package-99 city-loc-201)
  (at package-100 city-loc-102)
  (at package-101 city-loc-62)
  (at package-102 city-loc-208)
  (at package-103 city-loc-194)
  (at package-104 city-loc-222)
  (at package-105 city-loc-97)
  (at package-106 city-loc-197)
  (at package-107 city-loc-268)
  (at package-108 city-loc-212)
  (at package-109 city-loc-244)
  (at package-110 city-loc-172)
  (at package-111 city-loc-81)
  (at package-112 city-loc-77)
  (at package-113 city-loc-262)
  (at package-114 city-loc-174)
  (at package-115 city-loc-151)
  (at package-116 city-loc-22)
  (at package-117 city-loc-29)
  (at package-118 city-loc-245)
  (at package-119 city-loc-193)
  (at package-120 city-loc-247)
  (at package-121 city-loc-169)
  (at package-122 city-loc-15)
  (at package-123 city-loc-238)
  (at package-124 city-loc-32)
  (at package-125 city-loc-236)
  (at package-126 city-loc-262)
  (at package-127 city-loc-79)
  (at package-128 city-loc-70)
  (at package-129 city-loc-206)
  (at package-130 city-loc-153)
  (at package-131 city-loc-17)
  (at package-132 city-loc-153)
  (at package-133 city-loc-87)
  (at package-134 city-loc-245)
  (at package-135 city-loc-42)
  (at package-136 city-loc-149)
  (at package-137 city-loc-102)
  (at package-138 city-loc-138)
  (at package-139 city-loc-191)
  (at package-140 city-loc-72)
  (at package-141 city-loc-226)
  (at package-142 city-loc-102)
  (at package-143 city-loc-41)
  (at package-144 city-loc-269)
  (at package-145 city-loc-186)
  (at package-146 city-loc-224)
  (at package-147 city-loc-201)
  (at package-148 city-loc-215)
  (at package-149 city-loc-234)
  (at package-150 city-loc-215)
  (at package-151 city-loc-266)
  (at package-152 city-loc-179)
  (at package-153 city-loc-149)
  (at package-154 city-loc-211)
  (at package-155 city-loc-44)
  (at package-156 city-loc-112)
  (at package-157 city-loc-47)
  (at package-158 city-loc-214)
  (at package-159 city-loc-167)
  (at package-160 city-loc-200)
  (at package-161 city-loc-210)
  (at package-162 city-loc-191)
  (at package-163 city-loc-6)
  (at package-164 city-loc-6)
  (at package-165 city-loc-162)
  (at package-166 city-loc-212)
  (at package-167 city-loc-38)
  (at package-168 city-loc-204)
  (at package-169 city-loc-209)
  (at package-170 city-loc-32)
  (at package-171 city-loc-193)
  (at package-172 city-loc-96)
  (at package-173 city-loc-4)
  (at package-174 city-loc-137)
  (at package-175 city-loc-41)
  (at package-176 city-loc-25)
  (at package-177 city-loc-103)
  (at package-178 city-loc-3)
  (at package-179 city-loc-77)
  (at package-180 city-loc-131)
  (at package-181 city-loc-17)
  (at package-182 city-loc-202)
  (at package-183 city-loc-47)
  (at package-184 city-loc-162)
  (at package-185 city-loc-202)
  (at package-186 city-loc-137)
  (at package-187 city-loc-87)
  (at package-188 city-loc-109)
  (at package-189 city-loc-131)
  (at package-190 city-loc-66)
  (at package-191 city-loc-20)
  (at package-192 city-loc-91)
  (at package-193 city-loc-61)
  (at package-194 city-loc-127)
  (at package-195 city-loc-19)
  (at package-196 city-loc-42)
  (at package-197 city-loc-168)
  (at package-198 city-loc-39)
  (at package-199 city-loc-112)
  (at package-200 city-loc-124)
  (at package-201 city-loc-235)
  (at package-202 city-loc-183)
  (at package-203 city-loc-199)
  (at package-204 city-loc-232)
  (at package-205 city-loc-246)
  (at package-206 city-loc-202)
  (at package-207 city-loc-67)
  (at package-208 city-loc-101)
  (at package-209 city-loc-236)
  (at package-210 city-loc-239)
  (at package-211 city-loc-4)
  (at package-212 city-loc-26)
  (at package-213 city-loc-190)
  (at package-214 city-loc-254)
  (at package-215 city-loc-164)
  (at package-216 city-loc-255)
  (at package-217 city-loc-107)
  (at package-218 city-loc-32)
  (at package-219 city-loc-29)
  (at package-220 city-loc-218)
  (at package-221 city-loc-124)
  (at package-222 city-loc-255)
  (at package-223 city-loc-238)
  (at package-224 city-loc-245)
  (at package-225 city-loc-156)
  (at package-226 city-loc-109)
  (at package-227 city-loc-240)
  (at package-228 city-loc-243)
  (at package-229 city-loc-222)
  (at package-230 city-loc-158)
  (at package-231 city-loc-96)
  (at package-232 city-loc-45)
  (at package-233 city-loc-67)
  (at package-234 city-loc-199)
  (at package-235 city-loc-119)
  (at package-236 city-loc-96)
  (at package-237 city-loc-118)
  (at package-238 city-loc-229)
  (at package-239 city-loc-37)
  (at package-240 city-loc-93)
  (at package-241 city-loc-100)
  (at package-242 city-loc-253)
  (at package-243 city-loc-257)
  (at package-244 city-loc-240)
  (at package-245 city-loc-202)
  (at package-246 city-loc-1)
  (at package-247 city-loc-31)
  (at package-248 city-loc-52)
  (at package-249 city-loc-46)
  (at package-250 city-loc-135)
  (at package-251 city-loc-179)
  (at package-252 city-loc-163)
  (at package-253 city-loc-260)
  (at package-254 city-loc-256)
  (at package-255 city-loc-25)
  (at package-256 city-loc-238)
  (at package-257 city-loc-243)
  (at package-258 city-loc-204)
  (at package-259 city-loc-244)
  (at package-260 city-loc-221)
  (at package-261 city-loc-268)
  (at package-262 city-loc-255)
  (at package-263 city-loc-105)
  (at package-264 city-loc-219)
  (at package-265 city-loc-206)
  (at package-266 city-loc-97)
  (at package-267 city-loc-268)
  (at package-268 city-loc-46)
  (at package-269 city-loc-268)
 ))
 (:metric minimize (total-cost))
)
