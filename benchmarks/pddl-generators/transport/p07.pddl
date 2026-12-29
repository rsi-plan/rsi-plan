; Transport city-sequential-321nodes-1000size-3degree-100mindistance-18trucks-321packages-7seed

(define (problem transport-city-sequential-321nodes-1000size-3degree-100mindistance-18trucks-321packages-7seed)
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
  city-loc-270 - location
  city-loc-271 - location
  city-loc-272 - location
  city-loc-273 - location
  city-loc-274 - location
  city-loc-275 - location
  city-loc-276 - location
  city-loc-277 - location
  city-loc-278 - location
  city-loc-279 - location
  city-loc-280 - location
  city-loc-281 - location
  city-loc-282 - location
  city-loc-283 - location
  city-loc-284 - location
  city-loc-285 - location
  city-loc-286 - location
  city-loc-287 - location
  city-loc-288 - location
  city-loc-289 - location
  city-loc-290 - location
  city-loc-291 - location
  city-loc-292 - location
  city-loc-293 - location
  city-loc-294 - location
  city-loc-295 - location
  city-loc-296 - location
  city-loc-297 - location
  city-loc-298 - location
  city-loc-299 - location
  city-loc-300 - location
  city-loc-301 - location
  city-loc-302 - location
  city-loc-303 - location
  city-loc-304 - location
  city-loc-305 - location
  city-loc-306 - location
  city-loc-307 - location
  city-loc-308 - location
  city-loc-309 - location
  city-loc-310 - location
  city-loc-311 - location
  city-loc-312 - location
  city-loc-313 - location
  city-loc-314 - location
  city-loc-315 - location
  city-loc-316 - location
  city-loc-317 - location
  city-loc-318 - location
  city-loc-319 - location
  city-loc-320 - location
  city-loc-321 - location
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
  truck-16 - vehicle
  truck-17 - vehicle
  truck-18 - vehicle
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
  package-270 - package
  package-271 - package
  package-272 - package
  package-273 - package
  package-274 - package
  package-275 - package
  package-276 - package
  package-277 - package
  package-278 - package
  package-279 - package
  package-280 - package
  package-281 - package
  package-282 - package
  package-283 - package
  package-284 - package
  package-285 - package
  package-286 - package
  package-287 - package
  package-288 - package
  package-289 - package
  package-290 - package
  package-291 - package
  package-292 - package
  package-293 - package
  package-294 - package
  package-295 - package
  package-296 - package
  package-297 - package
  package-298 - package
  package-299 - package
  package-300 - package
  package-301 - package
  package-302 - package
  package-303 - package
  package-304 - package
  package-305 - package
  package-306 - package
  package-307 - package
  package-308 - package
  package-309 - package
  package-310 - package
  package-311 - package
  package-312 - package
  package-313 - package
  package-314 - package
  package-315 - package
  package-316 - package
  package-317 - package
  package-318 - package
  package-319 - package
  package-320 - package
  package-321 - package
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
  ; 1617,1897 -> 1680,1813
  (road city-loc-14 city-loc-6)
  (= (road-length city-loc-14 city-loc-6) 11)
  ; 1680,1813 -> 1617,1897
  (road city-loc-6 city-loc-14)
  (= (road-length city-loc-6 city-loc-14) 11)
  ; 856,1862 -> 959,1861
  (road city-loc-18 city-loc-4)
  (= (road-length city-loc-18 city-loc-4) 11)
  ; 959,1861 -> 856,1862
  (road city-loc-4 city-loc-18)
  (= (road-length city-loc-4 city-loc-18) 11)
  ; 984,1394 -> 1113,1351
  (road city-loc-29 city-loc-15)
  (= (road-length city-loc-29 city-loc-15) 14)
  ; 1113,1351 -> 984,1394
  (road city-loc-15 city-loc-29)
  (= (road-length city-loc-15 city-loc-29) 14)
  ; 1815,1834 -> 1680,1813
  (road city-loc-35 city-loc-6)
  (= (road-length city-loc-35 city-loc-6) 14)
  ; 1680,1813 -> 1815,1834
  (road city-loc-6 city-loc-35)
  (= (road-length city-loc-6 city-loc-35) 14)
  ; 1090,2020 -> 1183,1952
  (road city-loc-45 city-loc-22)
  (= (road-length city-loc-45 city-loc-22) 12)
  ; 1183,1952 -> 1090,2020
  (road city-loc-22 city-loc-45)
  (= (road-length city-loc-22 city-loc-45) 12)
  ; 2067,2023 -> 1963,2062
  (road city-loc-47 city-loc-17)
  (= (road-length city-loc-47 city-loc-17) 12)
  ; 1963,2062 -> 2067,2023
  (road city-loc-17 city-loc-47)
  (= (road-length city-loc-17 city-loc-47) 12)
  ; 560,1473 -> 676,1430
  (road city-loc-48 city-loc-40)
  (= (road-length city-loc-48 city-loc-40) 13)
  ; 676,1430 -> 560,1473
  (road city-loc-40 city-loc-48)
  (= (road-length city-loc-40 city-loc-48) 13)
  ; 641,1108 -> 637,1210
  (road city-loc-50 city-loc-28)
  (= (road-length city-loc-50 city-loc-28) 11)
  ; 637,1210 -> 641,1108
  (road city-loc-28 city-loc-50)
  (= (road-length city-loc-28 city-loc-50) 11)
  ; 1682,339 -> 1715,448
  (road city-loc-55 city-loc-30)
  (= (road-length city-loc-55 city-loc-30) 12)
  ; 1715,448 -> 1682,339
  (road city-loc-30 city-loc-55)
  (= (road-length city-loc-30 city-loc-55) 12)
  ; 1693,214 -> 1682,339
  (road city-loc-60 city-loc-55)
  (= (road-length city-loc-60 city-loc-55) 13)
  ; 1682,339 -> 1693,214
  (road city-loc-55 city-loc-60)
  (= (road-length city-loc-55 city-loc-60) 13)
  ; 1005,1499 -> 984,1394
  (road city-loc-61 city-loc-29)
  (= (road-length city-loc-61 city-loc-29) 11)
  ; 984,1394 -> 1005,1499
  (road city-loc-29 city-loc-61)
  (= (road-length city-loc-29 city-loc-61) 11)
  ; 1382,1598 -> 1281,1589
  (road city-loc-62 city-loc-27)
  (= (road-length city-loc-62 city-loc-27) 11)
  ; 1281,1589 -> 1382,1598
  (road city-loc-27 city-loc-62)
  (= (road-length city-loc-27 city-loc-62) 11)
  ; 1633,2236 -> 1523,2206
  (road city-loc-64 city-loc-19)
  (= (road-length city-loc-64 city-loc-19) 12)
  ; 1523,2206 -> 1633,2236
  (road city-loc-19 city-loc-64)
  (= (road-length city-loc-19 city-loc-64) 12)
  ; 1524,1959 -> 1617,1897
  (road city-loc-69 city-loc-14)
  (= (road-length city-loc-69 city-loc-14) 12)
  ; 1617,1897 -> 1524,1959
  (road city-loc-14 city-loc-69)
  (= (road-length city-loc-14 city-loc-69) 12)
  ; 127,627 -> 252,607
  (road city-loc-74 city-loc-23)
  (= (road-length city-loc-74 city-loc-23) 13)
  ; 252,607 -> 127,627
  (road city-loc-23 city-loc-74)
  (= (road-length city-loc-23 city-loc-74) 13)
  ; 2009,846 -> 1965,721
  (road city-loc-75 city-loc-70)
  (= (road-length city-loc-75 city-loc-70) 14)
  ; 1965,721 -> 2009,846
  (road city-loc-70 city-loc-75)
  (= (road-length city-loc-70 city-loc-75) 14)
  ; 1468,2096 -> 1523,2206
  (road city-loc-77 city-loc-19)
  (= (road-length city-loc-77 city-loc-19) 13)
  ; 1523,2206 -> 1468,2096
  (road city-loc-19 city-loc-77)
  (= (road-length city-loc-19 city-loc-77) 13)
  ; 1468,2096 -> 1524,1959
  (road city-loc-77 city-loc-69)
  (= (road-length city-loc-77 city-loc-69) 15)
  ; 1524,1959 -> 1468,2096
  (road city-loc-69 city-loc-77)
  (= (road-length city-loc-69 city-loc-77) 15)
  ; 37,1772 -> 90,1685
  (road city-loc-79 city-loc-59)
  (= (road-length city-loc-79 city-loc-59) 11)
  ; 90,1685 -> 37,1772
  (road city-loc-59 city-loc-79)
  (= (road-length city-loc-59 city-loc-79) 11)
  ; 91,859 -> 193,965
  (road city-loc-80 city-loc-53)
  (= (road-length city-loc-80 city-loc-53) 15)
  ; 193,965 -> 91,859
  (road city-loc-53 city-loc-80)
  (= (road-length city-loc-53 city-loc-80) 15)
  ; 2245,1750 -> 2188,1640
  (road city-loc-81 city-loc-9)
  (= (road-length city-loc-81 city-loc-9) 13)
  ; 2188,1640 -> 2245,1750
  (road city-loc-9 city-loc-81)
  (= (road-length city-loc-9 city-loc-81) 13)
  ; 86,2126 -> 54,2225
  (road city-loc-82 city-loc-20)
  (= (road-length city-loc-82 city-loc-20) 11)
  ; 54,2225 -> 86,2126
  (road city-loc-20 city-loc-82)
  (= (road-length city-loc-20 city-loc-82) 11)
  ; 86,2126 -> 14,2054
  (road city-loc-82 city-loc-57)
  (= (road-length city-loc-82 city-loc-57) 11)
  ; 14,2054 -> 86,2126
  (road city-loc-57 city-loc-82)
  (= (road-length city-loc-57 city-loc-82) 11)
  ; 1594,645 -> 1711,683
  (road city-loc-83 city-loc-7)
  (= (road-length city-loc-83 city-loc-7) 13)
  ; 1711,683 -> 1594,645
  (road city-loc-7 city-loc-83)
  (= (road-length city-loc-7 city-loc-83) 13)
  ; 1808,1951 -> 1776,2046
  (road city-loc-86 city-loc-5)
  (= (road-length city-loc-86 city-loc-5) 10)
  ; 1776,2046 -> 1808,1951
  (road city-loc-5 city-loc-86)
  (= (road-length city-loc-5 city-loc-86) 10)
  ; 1808,1951 -> 1815,1834
  (road city-loc-86 city-loc-35)
  (= (road-length city-loc-86 city-loc-35) 12)
  ; 1815,1834 -> 1808,1951
  (road city-loc-35 city-loc-86)
  (= (road-length city-loc-35 city-loc-86) 12)
  ; 1960,975 -> 2009,846
  (road city-loc-88 city-loc-75)
  (= (road-length city-loc-88 city-loc-75) 14)
  ; 2009,846 -> 1960,975
  (road city-loc-75 city-loc-88)
  (= (road-length city-loc-75 city-loc-88) 14)
  ; 55,1887 -> 37,1772
  (road city-loc-89 city-loc-79)
  (= (road-length city-loc-89 city-loc-79) 12)
  ; 37,1772 -> 55,1887
  (road city-loc-79 city-loc-89)
  (= (road-length city-loc-79 city-loc-89) 12)
  ; 1917,436 -> 1898,564
  (road city-loc-90 city-loc-56)
  (= (road-length city-loc-90 city-loc-56) 13)
  ; 1898,564 -> 1917,436
  (road city-loc-56 city-loc-90)
  (= (road-length city-loc-56 city-loc-90) 13)
  ; 1084,1887 -> 959,1861
  (road city-loc-93 city-loc-4)
  (= (road-length city-loc-93 city-loc-4) 13)
  ; 959,1861 -> 1084,1887
  (road city-loc-4 city-loc-93)
  (= (road-length city-loc-4 city-loc-93) 13)
  ; 1084,1887 -> 1183,1952
  (road city-loc-93 city-loc-22)
  (= (road-length city-loc-93 city-loc-22) 12)
  ; 1183,1952 -> 1084,1887
  (road city-loc-22 city-loc-93)
  (= (road-length city-loc-22 city-loc-93) 12)
  ; 1084,1887 -> 1090,2020
  (road city-loc-93 city-loc-45)
  (= (road-length city-loc-93 city-loc-45) 14)
  ; 1090,2020 -> 1084,1887
  (road city-loc-45 city-loc-93)
  (= (road-length city-loc-45 city-loc-93) 14)
  ; 1443,114 -> 1299,117
  (road city-loc-94 city-loc-85)
  (= (road-length city-loc-94 city-loc-85) 15)
  ; 1299,117 -> 1443,114
  (road city-loc-85 city-loc-94)
  (= (road-length city-loc-85 city-loc-94) 15)
  ; 1243,1407 -> 1113,1351
  (road city-loc-95 city-loc-15)
  (= (road-length city-loc-95 city-loc-15) 15)
  ; 1113,1351 -> 1243,1407
  (road city-loc-15 city-loc-95)
  (= (road-length city-loc-15 city-loc-95) 15)
  ; 682,2123 -> 705,2242
  (road city-loc-97 city-loc-21)
  (= (road-length city-loc-97 city-loc-21) 13)
  ; 705,2242 -> 682,2123
  (road city-loc-21 city-loc-97)
  (= (road-length city-loc-21 city-loc-97) 13)
  ; 508,395 -> 389,381
  (road city-loc-98 city-loc-2)
  (= (road-length city-loc-98 city-loc-2) 12)
  ; 389,381 -> 508,395
  (road city-loc-2 city-loc-98)
  (= (road-length city-loc-2 city-loc-98) 12)
  ; 486,1562 -> 560,1473
  (road city-loc-99 city-loc-48)
  (= (road-length city-loc-99 city-loc-48) 12)
  ; 560,1473 -> 486,1562
  (road city-loc-48 city-loc-99)
  (= (road-length city-loc-48 city-loc-99) 12)
  ; 486,1562 -> 470,1689
  (road city-loc-99 city-loc-54)
  (= (road-length city-loc-99 city-loc-54) 13)
  ; 470,1689 -> 486,1562
  (road city-loc-54 city-loc-99)
  (= (road-length city-loc-54 city-loc-99) 13)
  ; 910,734 -> 973,863
  (road city-loc-101 city-loc-16)
  (= (road-length city-loc-101 city-loc-16) 15)
  ; 973,863 -> 910,734
  (road city-loc-16 city-loc-101)
  (= (road-length city-loc-16 city-loc-101) 15)
  ; 50,1565 -> 90,1685
  (road city-loc-102 city-loc-59)
  (= (road-length city-loc-102 city-loc-59) 13)
  ; 90,1685 -> 50,1565
  (road city-loc-59 city-loc-102)
  (= (road-length city-loc-59 city-loc-102) 13)
  ; 344,665 -> 252,607
  (road city-loc-103 city-loc-23)
  (= (road-length city-loc-103 city-loc-23) 11)
  ; 252,607 -> 344,665
  (road city-loc-23 city-loc-103)
  (= (road-length city-loc-23 city-loc-103) 11)
  ; 793,1995 -> 856,1862
  (road city-loc-104 city-loc-18)
  (= (road-length city-loc-104 city-loc-18) 15)
  ; 856,1862 -> 793,1995
  (road city-loc-18 city-loc-104)
  (= (road-length city-loc-18 city-loc-104) 15)
  ; 782,1520 -> 676,1430
  (road city-loc-106 city-loc-40)
  (= (road-length city-loc-106 city-loc-40) 14)
  ; 676,1430 -> 782,1520
  (road city-loc-40 city-loc-106)
  (= (road-length city-loc-40 city-loc-106) 14)
  ; 782,1520 -> 702,1593
  (road city-loc-106 city-loc-76)
  (= (road-length city-loc-106 city-loc-76) 11)
  ; 702,1593 -> 782,1520
  (road city-loc-76 city-loc-106)
  (= (road-length city-loc-76 city-loc-106) 11)
  ; 1352,472 -> 1382,579
  (road city-loc-107 city-loc-1)
  (= (road-length city-loc-107 city-loc-1) 12)
  ; 1382,579 -> 1352,472
  (road city-loc-1 city-loc-107)
  (= (road-length city-loc-1 city-loc-107) 12)
  ; 339,1154 -> 222,1121
  (road city-loc-108 city-loc-46)
  (= (road-length city-loc-108 city-loc-46) 13)
  ; 222,1121 -> 339,1154
  (road city-loc-46 city-loc-108)
  (= (road-length city-loc-46 city-loc-108) 13)
  ; 2188,1902 -> 2085,1810
  (road city-loc-109 city-loc-36)
  (= (road-length city-loc-109 city-loc-36) 14)
  ; 2085,1810 -> 2188,1902
  (road city-loc-36 city-loc-109)
  (= (road-length city-loc-36 city-loc-109) 14)
  ; 261,434 -> 389,381
  (road city-loc-111 city-loc-2)
  (= (road-length city-loc-111 city-loc-2) 14)
  ; 389,381 -> 261,434
  (road city-loc-2 city-loc-111)
  (= (road-length city-loc-2 city-loc-111) 14)
  ; 261,434 -> 215,325
  (road city-loc-111 city-loc-37)
  (= (road-length city-loc-111 city-loc-37) 12)
  ; 215,325 -> 261,434
  (road city-loc-37 city-loc-111)
  (= (road-length city-loc-37 city-loc-111) 12)
  ; 1404,1804 -> 1492,1731
  (road city-loc-112 city-loc-87)
  (= (road-length city-loc-112 city-loc-87) 12)
  ; 1492,1731 -> 1404,1804
  (road city-loc-87 city-loc-112)
  (= (road-length city-loc-87 city-loc-112) 12)
  ; 656,973 -> 544,921
  (road city-loc-114 city-loc-43)
  (= (road-length city-loc-114 city-loc-43) 13)
  ; 544,921 -> 656,973
  (road city-loc-43 city-loc-114)
  (= (road-length city-loc-43 city-loc-114) 13)
  ; 656,973 -> 641,1108
  (road city-loc-114 city-loc-50)
  (= (road-length city-loc-114 city-loc-50) 14)
  ; 641,1108 -> 656,973
  (road city-loc-50 city-loc-114)
  (= (road-length city-loc-50 city-loc-114) 14)
  ; 2102,2206 -> 2214,2231
  (road city-loc-116 city-loc-49)
  (= (road-length city-loc-116 city-loc-49) 12)
  ; 2214,2231 -> 2102,2206
  (road city-loc-49 city-loc-116)
  (= (road-length city-loc-49 city-loc-116) 12)
  ; 1958,1806 -> 1815,1834
  (road city-loc-117 city-loc-35)
  (= (road-length city-loc-117 city-loc-35) 15)
  ; 1815,1834 -> 1958,1806
  (road city-loc-35 city-loc-117)
  (= (road-length city-loc-35 city-loc-117) 15)
  ; 1958,1806 -> 2085,1810
  (road city-loc-117 city-loc-36)
  (= (road-length city-loc-117 city-loc-36) 13)
  ; 2085,1810 -> 1958,1806
  (road city-loc-36 city-loc-117)
  (= (road-length city-loc-36 city-loc-117) 13)
  ; 1958,1806 -> 1896,1676
  (road city-loc-117 city-loc-63)
  (= (road-length city-loc-117 city-loc-63) 15)
  ; 1896,1676 -> 1958,1806
  (road city-loc-63 city-loc-117)
  (= (road-length city-loc-63 city-loc-117) 15)
  ; 1461,212 -> 1472,344
  (road city-loc-118 city-loc-91)
  (= (road-length city-loc-118 city-loc-91) 14)
  ; 1472,344 -> 1461,212
  (road city-loc-91 city-loc-118)
  (= (road-length city-loc-91 city-loc-118) 14)
  ; 1461,212 -> 1443,114
  (road city-loc-118 city-loc-94)
  (= (road-length city-loc-118 city-loc-94) 10)
  ; 1443,114 -> 1461,212
  (road city-loc-94 city-loc-118)
  (= (road-length city-loc-94 city-loc-118) 10)
  ; 2045,79 -> 2140,200
  (road city-loc-119 city-loc-31)
  (= (road-length city-loc-119 city-loc-31) 16)
  ; 2140,200 -> 2045,79
  (road city-loc-31 city-loc-119)
  (= (road-length city-loc-31 city-loc-119) 16)
  ; 1578,49 -> 1443,114
  (road city-loc-122 city-loc-94)
  (= (road-length city-loc-122 city-loc-94) 15)
  ; 1443,114 -> 1578,49
  (road city-loc-94 city-loc-122)
  (= (road-length city-loc-94 city-loc-122) 15)
  ; 1307,1755 -> 1404,1804
  (road city-loc-123 city-loc-112)
  (= (road-length city-loc-123 city-loc-112) 11)
  ; 1404,1804 -> 1307,1755
  (road city-loc-112 city-loc-123)
  (= (road-length city-loc-112 city-loc-123) 11)
  ; 1632,803 -> 1711,683
  (road city-loc-124 city-loc-7)
  (= (road-length city-loc-124 city-loc-7) 15)
  ; 1711,683 -> 1632,803
  (road city-loc-7 city-loc-124)
  (= (road-length city-loc-7 city-loc-124) 15)
  ; 1281,699 -> 1173,693
  (road city-loc-125 city-loc-105)
  (= (road-length city-loc-125 city-loc-105) 11)
  ; 1173,693 -> 1281,699
  (road city-loc-105 city-loc-125)
  (= (road-length city-loc-105 city-loc-125) 11)
  ; 1494,1293 -> 1455,1438
  (road city-loc-126 city-loc-8)
  (= (road-length city-loc-126 city-loc-8) 15)
  ; 1455,1438 -> 1494,1293
  (road city-loc-8 city-loc-126)
  (= (road-length city-loc-8 city-loc-126) 15)
  ; 1494,1293 -> 1349,1236
  (road city-loc-126 city-loc-10)
  (= (road-length city-loc-126 city-loc-10) 16)
  ; 1349,1236 -> 1494,1293
  (road city-loc-10 city-loc-126)
  (= (road-length city-loc-10 city-loc-126) 16)
  ; 1494,1293 -> 1640,1342
  (road city-loc-126 city-loc-71)
  (= (road-length city-loc-126 city-loc-71) 16)
  ; 1640,1342 -> 1494,1293
  (road city-loc-71 city-loc-126)
  (= (road-length city-loc-71 city-loc-126) 16)
  ; 984,575 -> 946,471
  (road city-loc-127 city-loc-26)
  (= (road-length city-loc-127 city-loc-26) 12)
  ; 946,471 -> 984,575
  (road city-loc-26 city-loc-127)
  (= (road-length city-loc-26 city-loc-127) 12)
  ; 741,1343 -> 676,1430
  (road city-loc-128 city-loc-40)
  (= (road-length city-loc-128 city-loc-40) 11)
  ; 676,1430 -> 741,1343
  (road city-loc-40 city-loc-128)
  (= (road-length city-loc-40 city-loc-128) 11)
  ; 1365,2023 -> 1468,2096
  (road city-loc-129 city-loc-77)
  (= (road-length city-loc-129 city-loc-77) 13)
  ; 1468,2096 -> 1365,2023
  (road city-loc-77 city-loc-129)
  (= (road-length city-loc-77 city-loc-129) 13)
  ; 1988,1961 -> 1963,2062
  (road city-loc-131 city-loc-17)
  (= (road-length city-loc-131 city-loc-17) 11)
  ; 1963,2062 -> 1988,1961
  (road city-loc-17 city-loc-131)
  (= (road-length city-loc-17 city-loc-131) 11)
  ; 1988,1961 -> 2067,2023
  (road city-loc-131 city-loc-47)
  (= (road-length city-loc-131 city-loc-47) 10)
  ; 2067,2023 -> 1988,1961
  (road city-loc-47 city-loc-131)
  (= (road-length city-loc-47 city-loc-131) 10)
  ; 571,1293 -> 637,1210
  (road city-loc-134 city-loc-28)
  (= (road-length city-loc-134 city-loc-28) 11)
  ; 637,1210 -> 571,1293
  (road city-loc-28 city-loc-134)
  (= (road-length city-loc-28 city-loc-134) 11)
  ; 464,570 -> 344,665
  (road city-loc-135 city-loc-103)
  (= (road-length city-loc-135 city-loc-103) 16)
  ; 344,665 -> 464,570
  (road city-loc-103 city-loc-135)
  (= (road-length city-loc-103 city-loc-135) 16)
  ; 464,570 -> 564,608
  (road city-loc-135 city-loc-113)
  (= (road-length city-loc-135 city-loc-113) 11)
  ; 564,608 -> 464,570
  (road city-loc-113 city-loc-135)
  (= (road-length city-loc-113 city-loc-135) 11)
  ; 1900,323 -> 1917,436
  (road city-loc-136 city-loc-90)
  (= (road-length city-loc-136 city-loc-90) 12)
  ; 1917,436 -> 1900,323
  (road city-loc-90 city-loc-136)
  (= (road-length city-loc-90 city-loc-136) 12)
  ; 1619,2033 -> 1617,1897
  (road city-loc-137 city-loc-14)
  (= (road-length city-loc-137 city-loc-14) 14)
  ; 1617,1897 -> 1619,2033
  (road city-loc-14 city-loc-137)
  (= (road-length city-loc-14 city-loc-137) 14)
  ; 1619,2033 -> 1524,1959
  (road city-loc-137 city-loc-69)
  (= (road-length city-loc-137 city-loc-69) 12)
  ; 1524,1959 -> 1619,2033
  (road city-loc-69 city-loc-137)
  (= (road-length city-loc-69 city-loc-137) 12)
  ; 1571,329 -> 1682,339
  (road city-loc-138 city-loc-55)
  (= (road-length city-loc-138 city-loc-55) 12)
  ; 1682,339 -> 1571,329
  (road city-loc-55 city-loc-138)
  (= (road-length city-loc-55 city-loc-138) 12)
  ; 1571,329 -> 1472,344
  (road city-loc-138 city-loc-91)
  (= (road-length city-loc-138 city-loc-91) 10)
  ; 1472,344 -> 1571,329
  (road city-loc-91 city-loc-138)
  (= (road-length city-loc-91 city-loc-138) 10)
  ; 1179,1675 -> 1281,1589
  (road city-loc-139 city-loc-27)
  (= (road-length city-loc-139 city-loc-27) 14)
  ; 1281,1589 -> 1179,1675
  (road city-loc-27 city-loc-139)
  (= (road-length city-loc-27 city-loc-139) 14)
  ; 1179,1675 -> 1307,1755
  (road city-loc-139 city-loc-123)
  (= (road-length city-loc-139 city-loc-123) 16)
  ; 1307,1755 -> 1179,1675
  (road city-loc-123 city-loc-139)
  (= (road-length city-loc-123 city-loc-139) 16)
  ; 1203,579 -> 1173,693
  (road city-loc-141 city-loc-105)
  (= (road-length city-loc-141 city-loc-105) 12)
  ; 1173,693 -> 1203,579
  (road city-loc-105 city-loc-141)
  (= (road-length city-loc-105 city-loc-141) 12)
  ; 1203,579 -> 1281,699
  (road city-loc-141 city-loc-125)
  (= (road-length city-loc-141 city-loc-125) 15)
  ; 1281,699 -> 1203,579
  (road city-loc-125 city-loc-141)
  (= (road-length city-loc-125 city-loc-141) 15)
  ; 1055,306 -> 1169,208
  (road city-loc-142 city-loc-51)
  (= (road-length city-loc-142 city-loc-51) 15)
  ; 1169,208 -> 1055,306
  (road city-loc-51 city-loc-142)
  (= (road-length city-loc-51 city-loc-142) 15)
  ; 1055,306 -> 917,264
  (road city-loc-142 city-loc-67)
  (= (road-length city-loc-142 city-loc-67) 15)
  ; 917,264 -> 1055,306
  (road city-loc-67 city-loc-142)
  (= (road-length city-loc-67 city-loc-142) 15)
  ; 946,1632 -> 1005,1499
  (road city-loc-143 city-loc-61)
  (= (road-length city-loc-143 city-loc-61) 15)
  ; 1005,1499 -> 946,1632
  (road city-loc-61 city-loc-143)
  (= (road-length city-loc-61 city-loc-143) 15)
  ; 677,641 -> 668,794
  (road city-loc-144 city-loc-72)
  (= (road-length city-loc-144 city-loc-72) 16)
  ; 668,794 -> 677,641
  (road city-loc-72 city-loc-144)
  (= (road-length city-loc-72 city-loc-144) 16)
  ; 677,641 -> 564,608
  (road city-loc-144 city-loc-113)
  (= (road-length city-loc-144 city-loc-113) 12)
  ; 564,608 -> 677,641
  (road city-loc-113 city-loc-144)
  (= (road-length city-loc-113 city-loc-144) 12)
  ; 533,79 -> 550,178
  (road city-loc-145 city-loc-96)
  (= (road-length city-loc-145 city-loc-96) 10)
  ; 550,178 -> 533,79
  (road city-loc-96 city-loc-145)
  (= (road-length city-loc-96 city-loc-145) 10)
  ; 1032,996 -> 973,863
  (road city-loc-146 city-loc-16)
  (= (road-length city-loc-146 city-loc-16) 15)
  ; 973,863 -> 1032,996
  (road city-loc-16 city-loc-146)
  (= (road-length city-loc-16 city-loc-146) 15)
  ; 411,2236 -> 511,2143
  (road city-loc-147 city-loc-3)
  (= (road-length city-loc-147 city-loc-3) 14)
  ; 511,2143 -> 411,2236
  (road city-loc-3 city-loc-147)
  (= (road-length city-loc-3 city-loc-147) 14)
  ; 764,1028 -> 827,1147
  (road city-loc-148 city-loc-44)
  (= (road-length city-loc-148 city-loc-44) 14)
  ; 827,1147 -> 764,1028
  (road city-loc-44 city-loc-148)
  (= (road-length city-loc-44 city-loc-148) 14)
  ; 764,1028 -> 641,1108
  (road city-loc-148 city-loc-50)
  (= (road-length city-loc-148 city-loc-50) 15)
  ; 641,1108 -> 764,1028
  (road city-loc-50 city-loc-148)
  (= (road-length city-loc-50 city-loc-148) 15)
  ; 764,1028 -> 656,973
  (road city-loc-148 city-loc-114)
  (= (road-length city-loc-148 city-loc-114) 13)
  ; 656,973 -> 764,1028
  (road city-loc-114 city-loc-148)
  (= (road-length city-loc-114 city-loc-148) 13)
  ; 1265,869 -> 1293,1010
  (road city-loc-149 city-loc-34)
  (= (road-length city-loc-149 city-loc-34) 15)
  ; 1293,1010 -> 1265,869
  (road city-loc-34 city-loc-149)
  (= (road-length city-loc-34 city-loc-149) 15)
  ; 1265,869 -> 1409,822
  (road city-loc-149 city-loc-92)
  (= (road-length city-loc-149 city-loc-92) 16)
  ; 1409,822 -> 1265,869
  (road city-loc-92 city-loc-149)
  (= (road-length city-loc-92 city-loc-149) 16)
  ; 1402,705 -> 1382,579
  (road city-loc-150 city-loc-1)
  (= (road-length city-loc-150 city-loc-1) 13)
  ; 1382,579 -> 1402,705
  (road city-loc-1 city-loc-150)
  (= (road-length city-loc-1 city-loc-150) 13)
  ; 1402,705 -> 1409,822
  (road city-loc-150 city-loc-92)
  (= (road-length city-loc-150 city-loc-92) 12)
  ; 1409,822 -> 1402,705
  (road city-loc-92 city-loc-150)
  (= (road-length city-loc-92 city-loc-150) 12)
  ; 1402,705 -> 1281,699
  (road city-loc-150 city-loc-125)
  (= (road-length city-loc-150 city-loc-125) 13)
  ; 1281,699 -> 1402,705
  (road city-loc-125 city-loc-150)
  (= (road-length city-loc-125 city-loc-150) 13)
  ; 12,633 -> 127,627
  (road city-loc-151 city-loc-74)
  (= (road-length city-loc-151 city-loc-74) 12)
  ; 127,627 -> 12,633
  (road city-loc-74 city-loc-151)
  (= (road-length city-loc-74 city-loc-151) 12)
  ; 1838,1518 -> 1736,1614
  (road city-loc-154 city-loc-58)
  (= (road-length city-loc-154 city-loc-58) 14)
  ; 1736,1614 -> 1838,1518
  (road city-loc-58 city-loc-154)
  (= (road-length city-loc-58 city-loc-154) 14)
  ; 678,1932 -> 642,1798
  (road city-loc-155 city-loc-66)
  (= (road-length city-loc-155 city-loc-66) 14)
  ; 642,1798 -> 678,1932
  (road city-loc-66 city-loc-155)
  (= (road-length city-loc-66 city-loc-155) 14)
  ; 678,1932 -> 793,1995
  (road city-loc-155 city-loc-104)
  (= (road-length city-loc-155 city-loc-104) 14)
  ; 793,1995 -> 678,1932
  (road city-loc-104 city-loc-155)
  (= (road-length city-loc-104 city-loc-155) 14)
  ; 1864,1255 -> 1916,1134
  (road city-loc-156 city-loc-42)
  (= (road-length city-loc-156 city-loc-42) 14)
  ; 1916,1134 -> 1864,1255
  (road city-loc-42 city-loc-156)
  (= (road-length city-loc-42 city-loc-156) 14)
  ; 7,124 -> 76,28
  (road city-loc-157 city-loc-52)
  (= (road-length city-loc-157 city-loc-52) 12)
  ; 76,28 -> 7,124
  (road city-loc-52 city-loc-157)
  (= (road-length city-loc-52 city-loc-157) 12)
  ; 892,2018 -> 793,1995
  (road city-loc-158 city-loc-104)
  (= (road-length city-loc-158 city-loc-104) 11)
  ; 793,1995 -> 892,2018
  (road city-loc-104 city-loc-158)
  (= (road-length city-loc-104 city-loc-158) 11)
  ; 548,750 -> 668,794
  (road city-loc-159 city-loc-72)
  (= (road-length city-loc-159 city-loc-72) 13)
  ; 668,794 -> 548,750
  (road city-loc-72 city-loc-159)
  (= (road-length city-loc-72 city-loc-159) 13)
  ; 548,750 -> 564,608
  (road city-loc-159 city-loc-113)
  (= (road-length city-loc-159 city-loc-113) 15)
  ; 564,608 -> 548,750
  (road city-loc-113 city-loc-159)
  (= (road-length city-loc-113 city-loc-159) 15)
  ; 449,264 -> 389,381
  (road city-loc-160 city-loc-2)
  (= (road-length city-loc-160 city-loc-2) 14)
  ; 389,381 -> 449,264
  (road city-loc-2 city-loc-160)
  (= (road-length city-loc-2 city-loc-160) 14)
  ; 449,264 -> 330,210
  (road city-loc-160 city-loc-84)
  (= (road-length city-loc-160 city-loc-84) 14)
  ; 330,210 -> 449,264
  (road city-loc-84 city-loc-160)
  (= (road-length city-loc-84 city-loc-160) 14)
  ; 449,264 -> 550,178
  (road city-loc-160 city-loc-96)
  (= (road-length city-loc-160 city-loc-96) 14)
  ; 550,178 -> 449,264
  (road city-loc-96 city-loc-160)
  (= (road-length city-loc-96 city-loc-160) 14)
  ; 449,264 -> 508,395
  (road city-loc-160 city-loc-98)
  (= (road-length city-loc-160 city-loc-98) 15)
  ; 508,395 -> 449,264
  (road city-loc-98 city-loc-160)
  (= (road-length city-loc-98 city-loc-160) 15)
  ; 1153,1492 -> 1113,1351
  (road city-loc-161 city-loc-15)
  (= (road-length city-loc-161 city-loc-15) 15)
  ; 1113,1351 -> 1153,1492
  (road city-loc-15 city-loc-161)
  (= (road-length city-loc-15 city-loc-161) 15)
  ; 1153,1492 -> 1005,1499
  (road city-loc-161 city-loc-61)
  (= (road-length city-loc-161 city-loc-61) 15)
  ; 1005,1499 -> 1153,1492
  (road city-loc-61 city-loc-161)
  (= (road-length city-loc-61 city-loc-161) 15)
  ; 1153,1492 -> 1243,1407
  (road city-loc-161 city-loc-95)
  (= (road-length city-loc-161 city-loc-95) 13)
  ; 1243,1407 -> 1153,1492
  (road city-loc-95 city-loc-161)
  (= (road-length city-loc-95 city-loc-161) 13)
  ; 864,1296 -> 984,1394
  (road city-loc-162 city-loc-29)
  (= (road-length city-loc-162 city-loc-29) 16)
  ; 984,1394 -> 864,1296
  (road city-loc-29 city-loc-162)
  (= (road-length city-loc-29 city-loc-162) 16)
  ; 864,1296 -> 827,1147
  (road city-loc-162 city-loc-44)
  (= (road-length city-loc-162 city-loc-44) 16)
  ; 827,1147 -> 864,1296
  (road city-loc-44 city-loc-162)
  (= (road-length city-loc-44 city-loc-162) 16)
  ; 864,1296 -> 741,1343
  (road city-loc-162 city-loc-128)
  (= (road-length city-loc-162 city-loc-128) 14)
  ; 741,1343 -> 864,1296
  (road city-loc-128 city-loc-162)
  (= (road-length city-loc-128 city-loc-162) 14)
  ; 1134,972 -> 1032,996
  (road city-loc-164 city-loc-146)
  (= (road-length city-loc-164 city-loc-146) 11)
  ; 1032,996 -> 1134,972
  (road city-loc-146 city-loc-164)
  (= (road-length city-loc-146 city-loc-164) 11)
  ; 1995,209 -> 2140,200
  (road city-loc-165 city-loc-31)
  (= (road-length city-loc-165 city-loc-31) 15)
  ; 2140,200 -> 1995,209
  (road city-loc-31 city-loc-165)
  (= (road-length city-loc-31 city-loc-165) 15)
  ; 1995,209 -> 2045,79
  (road city-loc-165 city-loc-119)
  (= (road-length city-loc-165 city-loc-119) 14)
  ; 2045,79 -> 1995,209
  (road city-loc-119 city-loc-165)
  (= (road-length city-loc-119 city-loc-165) 14)
  ; 1995,209 -> 1900,323
  (road city-loc-165 city-loc-136)
  (= (road-length city-loc-165 city-loc-136) 15)
  ; 1900,323 -> 1995,209
  (road city-loc-136 city-loc-165)
  (= (road-length city-loc-136 city-loc-165) 15)
  ; 2215,440 -> 2084,406
  (road city-loc-166 city-loc-120)
  (= (road-length city-loc-166 city-loc-120) 14)
  ; 2084,406 -> 2215,440
  (road city-loc-120 city-loc-166)
  (= (road-length city-loc-120 city-loc-166) 14)
  ; 384,2062 -> 511,2143
  (road city-loc-167 city-loc-3)
  (= (road-length city-loc-167 city-loc-3) 16)
  ; 511,2143 -> 384,2062
  (road city-loc-3 city-loc-167)
  (= (road-length city-loc-3 city-loc-167) 16)
  ; 2158,1452 -> 2067,1344
  (road city-loc-168 city-loc-65)
  (= (road-length city-loc-168 city-loc-65) 15)
  ; 2067,1344 -> 2158,1452
  (road city-loc-65 city-loc-168)
  (= (road-length city-loc-65 city-loc-168) 15)
  ; 1673,109 -> 1693,214
  (road city-loc-169 city-loc-60)
  (= (road-length city-loc-169 city-loc-60) 11)
  ; 1693,214 -> 1673,109
  (road city-loc-60 city-loc-169)
  (= (road-length city-loc-60 city-loc-169) 11)
  ; 1673,109 -> 1578,49
  (road city-loc-169 city-loc-122)
  (= (road-length city-loc-169 city-loc-122) 12)
  ; 1578,49 -> 1673,109
  (road city-loc-122 city-loc-169)
  (= (road-length city-loc-122 city-loc-169) 12)
  ; 360,1925 -> 384,2062
  (road city-loc-170 city-loc-167)
  (= (road-length city-loc-170 city-loc-167) 14)
  ; 384,2062 -> 360,1925
  (road city-loc-167 city-loc-170)
  (= (road-length city-loc-167 city-loc-170) 14)
  ; 1913,1450 -> 1838,1518
  (road city-loc-171 city-loc-154)
  (= (road-length city-loc-171 city-loc-154) 11)
  ; 1838,1518 -> 1913,1450
  (road city-loc-154 city-loc-171)
  (= (road-length city-loc-154 city-loc-171) 11)
  ; 210,1636 -> 302,1582
  (road city-loc-174 city-loc-12)
  (= (road-length city-loc-174 city-loc-12) 11)
  ; 302,1582 -> 210,1636
  (road city-loc-12 city-loc-174)
  (= (road-length city-loc-12 city-loc-174) 11)
  ; 210,1636 -> 90,1685
  (road city-loc-174 city-loc-59)
  (= (road-length city-loc-174 city-loc-59) 13)
  ; 90,1685 -> 210,1636
  (road city-loc-59 city-loc-174)
  (= (road-length city-loc-59 city-loc-174) 13)
  ; 210,1636 -> 225,1771
  (road city-loc-174 city-loc-130)
  (= (road-length city-loc-174 city-loc-130) 14)
  ; 225,1771 -> 210,1636
  (road city-loc-130 city-loc-174)
  (= (road-length city-loc-130 city-loc-174) 14)
  ; 127,1486 -> 50,1565
  (road city-loc-175 city-loc-102)
  (= (road-length city-loc-175 city-loc-102) 11)
  ; 50,1565 -> 127,1486
  (road city-loc-102 city-loc-175)
  (= (road-length city-loc-102 city-loc-175) 11)
  ; 127,1486 -> 169,1391
  (road city-loc-175 city-loc-140)
  (= (road-length city-loc-175 city-loc-140) 11)
  ; 169,1391 -> 127,1486
  (road city-loc-140 city-loc-175)
  (= (road-length city-loc-140 city-loc-175) 11)
  ; 387,1776 -> 470,1689
  (road city-loc-176 city-loc-54)
  (= (road-length city-loc-176 city-loc-54) 12)
  ; 470,1689 -> 387,1776
  (road city-loc-54 city-loc-176)
  (= (road-length city-loc-54 city-loc-176) 12)
  ; 387,1776 -> 360,1925
  (road city-loc-176 city-loc-170)
  (= (road-length city-loc-176 city-loc-170) 16)
  ; 360,1925 -> 387,1776
  (road city-loc-170 city-loc-176)
  (= (road-length city-loc-170 city-loc-176) 16)
  ; 1727,1109 -> 1662,1187
  (road city-loc-177 city-loc-163)
  (= (road-length city-loc-177 city-loc-163) 11)
  ; 1662,1187 -> 1727,1109
  (road city-loc-163 city-loc-177)
  (= (road-length city-loc-163 city-loc-177) 11)
  ; 125,453 -> 215,325
  (road city-loc-178 city-loc-37)
  (= (road-length city-loc-178 city-loc-37) 16)
  ; 215,325 -> 125,453
  (road city-loc-37 city-loc-178)
  (= (road-length city-loc-37 city-loc-178) 16)
  ; 125,453 -> 261,434
  (road city-loc-178 city-loc-111)
  (= (road-length city-loc-178 city-loc-111) 14)
  ; 261,434 -> 125,453
  (road city-loc-111 city-loc-178)
  (= (road-length city-loc-111 city-loc-178) 14)
  ; 2096,916 -> 2187,962
  (road city-loc-179 city-loc-68)
  (= (road-length city-loc-179 city-loc-68) 11)
  ; 2187,962 -> 2096,916
  (road city-loc-68 city-loc-179)
  (= (road-length city-loc-68 city-loc-179) 11)
  ; 2096,916 -> 2009,846
  (road city-loc-179 city-loc-75)
  (= (road-length city-loc-179 city-loc-75) 12)
  ; 2009,846 -> 2096,916
  (road city-loc-75 city-loc-179)
  (= (road-length city-loc-75 city-loc-179) 12)
  ; 2096,916 -> 1960,975
  (road city-loc-179 city-loc-88)
  (= (road-length city-loc-179 city-loc-88) 15)
  ; 1960,975 -> 2096,916
  (road city-loc-88 city-loc-179)
  (= (road-length city-loc-88 city-loc-179) 15)
  ; 2096,916 -> 2201,803
  (road city-loc-179 city-loc-153)
  (= (road-length city-loc-179 city-loc-153) 16)
  ; 2201,803 -> 2096,916
  (road city-loc-153 city-loc-179)
  (= (road-length city-loc-153 city-loc-179) 16)
  ; 1769,892 -> 1850,834
  (road city-loc-180 city-loc-73)
  (= (road-length city-loc-180 city-loc-73) 10)
  ; 1850,834 -> 1769,892
  (road city-loc-73 city-loc-180)
  (= (road-length city-loc-73 city-loc-180) 10)
  ; 805,264 -> 917,264
  (road city-loc-181 city-loc-67)
  (= (road-length city-loc-181 city-loc-67) 12)
  ; 917,264 -> 805,264
  (road city-loc-67 city-loc-181)
  (= (road-length city-loc-67 city-loc-181) 12)
  ; 805,264 -> 698,261
  (road city-loc-181 city-loc-100)
  (= (road-length city-loc-181 city-loc-100) 11)
  ; 698,261 -> 805,264
  (road city-loc-100 city-loc-181)
  (= (road-length city-loc-100 city-loc-181) 11)
  ; 1067,771 -> 973,863
  (road city-loc-182 city-loc-16)
  (= (road-length city-loc-182 city-loc-16) 14)
  ; 973,863 -> 1067,771
  (road city-loc-16 city-loc-182)
  (= (road-length city-loc-16 city-loc-182) 14)
  ; 1067,771 -> 1173,693
  (road city-loc-182 city-loc-105)
  (= (road-length city-loc-182 city-loc-105) 14)
  ; 1173,693 -> 1067,771
  (road city-loc-105 city-loc-182)
  (= (road-length city-loc-105 city-loc-182) 14)
  ; 1244,23 -> 1143,52
  (road city-loc-183 city-loc-11)
  (= (road-length city-loc-183 city-loc-11) 11)
  ; 1143,52 -> 1244,23
  (road city-loc-11 city-loc-183)
  (= (road-length city-loc-11 city-loc-183) 11)
  ; 1244,23 -> 1299,117
  (road city-loc-183 city-loc-85)
  (= (road-length city-loc-183 city-loc-85) 11)
  ; 1299,117 -> 1244,23
  (road city-loc-85 city-loc-183)
  (= (road-length city-loc-85 city-loc-183) 11)
  ; 161,1886 -> 215,2002
  (road city-loc-184 city-loc-39)
  (= (road-length city-loc-184 city-loc-39) 13)
  ; 215,2002 -> 161,1886
  (road city-loc-39 city-loc-184)
  (= (road-length city-loc-39 city-loc-184) 13)
  ; 161,1886 -> 55,1887
  (road city-loc-184 city-loc-89)
  (= (road-length city-loc-184 city-loc-89) 11)
  ; 55,1887 -> 161,1886
  (road city-loc-89 city-loc-184)
  (= (road-length city-loc-89 city-loc-184) 11)
  ; 161,1886 -> 225,1771
  (road city-loc-184 city-loc-130)
  (= (road-length city-loc-184 city-loc-130) 14)
  ; 225,1771 -> 161,1886
  (road city-loc-130 city-loc-184)
  (= (road-length city-loc-130 city-loc-184) 14)
  ; 930,1005 -> 973,863
  (road city-loc-185 city-loc-16)
  (= (road-length city-loc-185 city-loc-16) 15)
  ; 973,863 -> 930,1005
  (road city-loc-16 city-loc-185)
  (= (road-length city-loc-16 city-loc-185) 15)
  ; 930,1005 -> 1032,996
  (road city-loc-185 city-loc-146)
  (= (road-length city-loc-185 city-loc-146) 11)
  ; 1032,996 -> 930,1005
  (road city-loc-146 city-loc-185)
  (= (road-length city-loc-146 city-loc-185) 11)
  ; 1596,1702 -> 1680,1813
  (road city-loc-186 city-loc-6)
  (= (road-length city-loc-186 city-loc-6) 14)
  ; 1680,1813 -> 1596,1702
  (road city-loc-6 city-loc-186)
  (= (road-length city-loc-6 city-loc-186) 14)
  ; 1596,1702 -> 1586,1568
  (road city-loc-186 city-loc-33)
  (= (road-length city-loc-186 city-loc-33) 14)
  ; 1586,1568 -> 1596,1702
  (road city-loc-33 city-loc-186)
  (= (road-length city-loc-33 city-loc-186) 14)
  ; 1596,1702 -> 1492,1731
  (road city-loc-186 city-loc-87)
  (= (road-length city-loc-186 city-loc-87) 11)
  ; 1492,1731 -> 1596,1702
  (road city-loc-87 city-loc-186)
  (= (road-length city-loc-87 city-loc-186) 11)
  ; 825,853 -> 973,863
  (road city-loc-187 city-loc-16)
  (= (road-length city-loc-187 city-loc-16) 15)
  ; 973,863 -> 825,853
  (road city-loc-16 city-loc-187)
  (= (road-length city-loc-16 city-loc-187) 15)
  ; 825,853 -> 910,734
  (road city-loc-187 city-loc-101)
  (= (road-length city-loc-187 city-loc-101) 15)
  ; 910,734 -> 825,853
  (road city-loc-101 city-loc-187)
  (= (road-length city-loc-101 city-loc-187) 15)
  ; 1782,86 -> 1693,214
  (road city-loc-188 city-loc-60)
  (= (road-length city-loc-188 city-loc-60) 16)
  ; 1693,214 -> 1782,86
  (road city-loc-60 city-loc-188)
  (= (road-length city-loc-60 city-loc-188) 16)
  ; 1782,86 -> 1673,109
  (road city-loc-188 city-loc-169)
  (= (road-length city-loc-188 city-loc-169) 12)
  ; 1673,109 -> 1782,86
  (road city-loc-169 city-loc-188)
  (= (road-length city-loc-169 city-loc-188) 12)
  ; 142,1203 -> 222,1121
  (road city-loc-189 city-loc-46)
  (= (road-length city-loc-189 city-loc-46) 12)
  ; 222,1121 -> 142,1203
  (road city-loc-46 city-loc-189)
  (= (road-length city-loc-46 city-loc-189) 12)
  ; 142,1203 -> 41,1157
  (road city-loc-189 city-loc-115)
  (= (road-length city-loc-189 city-loc-115) 12)
  ; 41,1157 -> 142,1203
  (road city-loc-115 city-loc-189)
  (= (road-length city-loc-115 city-loc-189) 12)
  ; 896,1518 -> 984,1394
  (road city-loc-190 city-loc-29)
  (= (road-length city-loc-190 city-loc-29) 16)
  ; 984,1394 -> 896,1518
  (road city-loc-29 city-loc-190)
  (= (road-length city-loc-29 city-loc-190) 16)
  ; 896,1518 -> 1005,1499
  (road city-loc-190 city-loc-61)
  (= (road-length city-loc-190 city-loc-61) 12)
  ; 1005,1499 -> 896,1518
  (road city-loc-61 city-loc-190)
  (= (road-length city-loc-61 city-loc-190) 12)
  ; 896,1518 -> 782,1520
  (road city-loc-190 city-loc-106)
  (= (road-length city-loc-190 city-loc-106) 12)
  ; 782,1520 -> 896,1518
  (road city-loc-106 city-loc-190)
  (= (road-length city-loc-106 city-loc-190) 12)
  ; 896,1518 -> 946,1632
  (road city-loc-190 city-loc-143)
  (= (road-length city-loc-190 city-loc-143) 13)
  ; 946,1632 -> 896,1518
  (road city-loc-143 city-loc-190)
  (= (road-length city-loc-143 city-loc-190) 13)
  ; 1408,1006 -> 1293,1010
  (road city-loc-191 city-loc-34)
  (= (road-length city-loc-191 city-loc-34) 12)
  ; 1293,1010 -> 1408,1006
  (road city-loc-34 city-loc-191)
  (= (road-length city-loc-34 city-loc-191) 12)
  ; 1656,1467 -> 1586,1568
  (road city-loc-192 city-loc-33)
  (= (road-length city-loc-192 city-loc-33) 13)
  ; 1586,1568 -> 1656,1467
  (road city-loc-33 city-loc-192)
  (= (road-length city-loc-33 city-loc-192) 13)
  ; 1656,1467 -> 1640,1342
  (road city-loc-192 city-loc-71)
  (= (road-length city-loc-192 city-loc-71) 13)
  ; 1640,1342 -> 1656,1467
  (road city-loc-71 city-loc-192)
  (= (road-length city-loc-71 city-loc-192) 13)
  ; 861,622 -> 910,734
  (road city-loc-193 city-loc-101)
  (= (road-length city-loc-193 city-loc-101) 13)
  ; 910,734 -> 861,622
  (road city-loc-101 city-loc-193)
  (= (road-length city-loc-101 city-loc-193) 13)
  ; 861,622 -> 984,575
  (road city-loc-193 city-loc-127)
  (= (road-length city-loc-193 city-loc-127) 14)
  ; 984,575 -> 861,622
  (road city-loc-127 city-loc-193)
  (= (road-length city-loc-127 city-loc-193) 14)
  ; 2015,1062 -> 1916,1134
  (road city-loc-194 city-loc-42)
  (= (road-length city-loc-194 city-loc-42) 13)
  ; 1916,1134 -> 2015,1062
  (road city-loc-42 city-loc-194)
  (= (road-length city-loc-42 city-loc-194) 13)
  ; 2015,1062 -> 1960,975
  (road city-loc-194 city-loc-88)
  (= (road-length city-loc-194 city-loc-88) 11)
  ; 1960,975 -> 2015,1062
  (road city-loc-88 city-loc-194)
  (= (road-length city-loc-88 city-loc-194) 11)
  ; 919,2121 -> 892,2018
  (road city-loc-195 city-loc-158)
  (= (road-length city-loc-195 city-loc-158) 11)
  ; 892,2018 -> 919,2121
  (road city-loc-158 city-loc-195)
  (= (road-length city-loc-158 city-loc-195) 11)
  ; 1996,2245 -> 2102,2206
  (road city-loc-196 city-loc-116)
  (= (road-length city-loc-196 city-loc-116) 12)
  ; 2102,2206 -> 1996,2245
  (road city-loc-116 city-loc-196)
  (= (road-length city-loc-116 city-loc-196) 12)
  ; 462,1009 -> 544,921
  (road city-loc-197 city-loc-43)
  (= (road-length city-loc-197 city-loc-43) 12)
  ; 544,921 -> 462,1009
  (road city-loc-43 city-loc-197)
  (= (road-length city-loc-43 city-loc-197) 12)
  ; 1213,1265 -> 1349,1236
  (road city-loc-198 city-loc-10)
  (= (road-length city-loc-198 city-loc-10) 14)
  ; 1349,1236 -> 1213,1265
  (road city-loc-10 city-loc-198)
  (= (road-length city-loc-10 city-loc-198) 14)
  ; 1213,1265 -> 1113,1351
  (road city-loc-198 city-loc-15)
  (= (road-length city-loc-198 city-loc-15) 14)
  ; 1113,1351 -> 1213,1265
  (road city-loc-15 city-loc-198)
  (= (road-length city-loc-15 city-loc-198) 14)
  ; 1213,1265 -> 1190,1131
  (road city-loc-198 city-loc-32)
  (= (road-length city-loc-198 city-loc-32) 14)
  ; 1190,1131 -> 1213,1265
  (road city-loc-32 city-loc-198)
  (= (road-length city-loc-32 city-loc-198) 14)
  ; 1213,1265 -> 1243,1407
  (road city-loc-198 city-loc-95)
  (= (road-length city-loc-198 city-loc-95) 15)
  ; 1243,1407 -> 1213,1265
  (road city-loc-95 city-loc-198)
  (= (road-length city-loc-95 city-loc-198) 15)
  ; 874,136 -> 946,28
  (road city-loc-199 city-loc-24)
  (= (road-length city-loc-199 city-loc-24) 13)
  ; 946,28 -> 874,136
  (road city-loc-24 city-loc-199)
  (= (road-length city-loc-24 city-loc-199) 13)
  ; 874,136 -> 917,264
  (road city-loc-199 city-loc-67)
  (= (road-length city-loc-199 city-loc-67) 14)
  ; 917,264 -> 874,136
  (road city-loc-67 city-loc-199)
  (= (road-length city-loc-67 city-loc-199) 14)
  ; 874,136 -> 805,264
  (road city-loc-199 city-loc-181)
  (= (road-length city-loc-199 city-loc-181) 15)
  ; 805,264 -> 874,136
  (road city-loc-181 city-loc-199)
  (= (road-length city-loc-181 city-loc-199) 15)
  ; 1427,2245 -> 1523,2206
  (road city-loc-200 city-loc-19)
  (= (road-length city-loc-200 city-loc-19) 11)
  ; 1523,2206 -> 1427,2245
  (road city-loc-19 city-loc-200)
  (= (road-length city-loc-19 city-loc-200) 11)
  ; 1427,2245 -> 1468,2096
  (road city-loc-200 city-loc-77)
  (= (road-length city-loc-200 city-loc-77) 16)
  ; 1468,2096 -> 1427,2245
  (road city-loc-77 city-loc-200)
  (= (road-length city-loc-77 city-loc-200) 16)
  ; 2069,670 -> 1965,721
  (road city-loc-201 city-loc-70)
  (= (road-length city-loc-201 city-loc-70) 12)
  ; 1965,721 -> 2069,670
  (road city-loc-70 city-loc-201)
  (= (road-length city-loc-70 city-loc-201) 12)
  ; 2069,670 -> 2203,618
  (road city-loc-201 city-loc-121)
  (= (road-length city-loc-201 city-loc-121) 15)
  ; 2203,618 -> 2069,670
  (road city-loc-121 city-loc-201)
  (= (road-length city-loc-121 city-loc-201) 15)
  ; 975,1278 -> 1113,1351
  (road city-loc-202 city-loc-15)
  (= (road-length city-loc-202 city-loc-15) 16)
  ; 1113,1351 -> 975,1278
  (road city-loc-15 city-loc-202)
  (= (road-length city-loc-15 city-loc-202) 16)
  ; 975,1278 -> 984,1394
  (road city-loc-202 city-loc-29)
  (= (road-length city-loc-202 city-loc-29) 12)
  ; 984,1394 -> 975,1278
  (road city-loc-29 city-loc-202)
  (= (road-length city-loc-29 city-loc-202) 12)
  ; 975,1278 -> 864,1296
  (road city-loc-202 city-loc-162)
  (= (road-length city-loc-202 city-loc-162) 12)
  ; 864,1296 -> 975,1278
  (road city-loc-162 city-loc-202)
  (= (road-length city-loc-162 city-loc-202) 12)
  ; 1500,882 -> 1409,822
  (road city-loc-203 city-loc-92)
  (= (road-length city-loc-203 city-loc-92) 11)
  ; 1409,822 -> 1500,882
  (road city-loc-92 city-loc-203)
  (= (road-length city-loc-92 city-loc-203) 11)
  ; 1500,882 -> 1632,803
  (road city-loc-203 city-loc-124)
  (= (road-length city-loc-203 city-loc-124) 16)
  ; 1632,803 -> 1500,882
  (road city-loc-124 city-loc-203)
  (= (road-length city-loc-124 city-loc-203) 16)
  ; 1500,882 -> 1408,1006
  (road city-loc-203 city-loc-191)
  (= (road-length city-loc-203 city-loc-191) 16)
  ; 1408,1006 -> 1500,882
  (road city-loc-191 city-loc-203)
  (= (road-length city-loc-191 city-loc-203) 16)
  ; 2123,1215 -> 2067,1344
  (road city-loc-204 city-loc-65)
  (= (road-length city-loc-204 city-loc-65) 15)
  ; 2067,1344 -> 2123,1215
  (road city-loc-65 city-loc-204)
  (= (road-length city-loc-65 city-loc-204) 15)
  ; 2123,1215 -> 2179,1124
  (road city-loc-204 city-loc-78)
  (= (road-length city-loc-204 city-loc-78) 11)
  ; 2179,1124 -> 2123,1215
  (road city-loc-78 city-loc-204)
  (= (road-length city-loc-78 city-loc-204) 11)
  ; 323,1468 -> 302,1582
  (road city-loc-205 city-loc-12)
  (= (road-length city-loc-205 city-loc-12) 12)
  ; 302,1582 -> 323,1468
  (road city-loc-12 city-loc-205)
  (= (road-length city-loc-12 city-loc-205) 12)
  ; 323,1468 -> 324,1316
  (road city-loc-205 city-loc-133)
  (= (road-length city-loc-205 city-loc-133) 16)
  ; 324,1316 -> 323,1468
  (road city-loc-133 city-loc-205)
  (= (road-length city-loc-133 city-loc-205) 16)
  ; 428,142 -> 330,210
  (road city-loc-206 city-loc-84)
  (= (road-length city-loc-206 city-loc-84) 12)
  ; 330,210 -> 428,142
  (road city-loc-84 city-loc-206)
  (= (road-length city-loc-84 city-loc-206) 12)
  ; 428,142 -> 550,178
  (road city-loc-206 city-loc-96)
  (= (road-length city-loc-206 city-loc-96) 13)
  ; 550,178 -> 428,142
  (road city-loc-96 city-loc-206)
  (= (road-length city-loc-96 city-loc-206) 13)
  ; 428,142 -> 533,79
  (road city-loc-206 city-loc-145)
  (= (road-length city-loc-206 city-loc-145) 13)
  ; 533,79 -> 428,142
  (road city-loc-145 city-loc-206)
  (= (road-length city-loc-145 city-loc-206) 13)
  ; 428,142 -> 364,39
  (road city-loc-206 city-loc-152)
  (= (road-length city-loc-206 city-loc-152) 13)
  ; 364,39 -> 428,142
  (road city-loc-152 city-loc-206)
  (= (road-length city-loc-152 city-loc-206) 13)
  ; 428,142 -> 449,264
  (road city-loc-206 city-loc-160)
  (= (road-length city-loc-206 city-loc-160) 13)
  ; 449,264 -> 428,142
  (road city-loc-160 city-loc-206)
  (= (road-length city-loc-160 city-loc-206) 13)
  ; 1016,1765 -> 959,1861
  (road city-loc-207 city-loc-4)
  (= (road-length city-loc-207 city-loc-4) 12)
  ; 959,1861 -> 1016,1765
  (road city-loc-4 city-loc-207)
  (= (road-length city-loc-4 city-loc-207) 12)
  ; 1016,1765 -> 1084,1887
  (road city-loc-207 city-loc-93)
  (= (road-length city-loc-207 city-loc-93) 14)
  ; 1084,1887 -> 1016,1765
  (road city-loc-93 city-loc-207)
  (= (road-length city-loc-93 city-loc-207) 14)
  ; 1016,1765 -> 946,1632
  (road city-loc-207 city-loc-143)
  (= (road-length city-loc-207 city-loc-143) 15)
  ; 946,1632 -> 1016,1765
  (road city-loc-143 city-loc-207)
  (= (road-length city-loc-143 city-loc-207) 15)
  ; 1603,482 -> 1715,448
  (road city-loc-208 city-loc-30)
  (= (road-length city-loc-208 city-loc-30) 12)
  ; 1715,448 -> 1603,482
  (road city-loc-30 city-loc-208)
  (= (road-length city-loc-30 city-loc-208) 12)
  ; 1603,482 -> 1571,329
  (road city-loc-208 city-loc-138)
  (= (road-length city-loc-208 city-loc-138) 16)
  ; 1571,329 -> 1603,482
  (road city-loc-138 city-loc-208)
  (= (road-length city-loc-138 city-loc-208) 16)
  ; 1561,170 -> 1693,214
  (road city-loc-209 city-loc-60)
  (= (road-length city-loc-209 city-loc-60) 14)
  ; 1693,214 -> 1561,170
  (road city-loc-60 city-loc-209)
  (= (road-length city-loc-60 city-loc-209) 14)
  ; 1561,170 -> 1443,114
  (road city-loc-209 city-loc-94)
  (= (road-length city-loc-209 city-loc-94) 14)
  ; 1443,114 -> 1561,170
  (road city-loc-94 city-loc-209)
  (= (road-length city-loc-94 city-loc-209) 14)
  ; 1561,170 -> 1461,212
  (road city-loc-209 city-loc-118)
  (= (road-length city-loc-209 city-loc-118) 11)
  ; 1461,212 -> 1561,170
  (road city-loc-118 city-loc-209)
  (= (road-length city-loc-118 city-loc-209) 11)
  ; 1561,170 -> 1578,49
  (road city-loc-209 city-loc-122)
  (= (road-length city-loc-209 city-loc-122) 13)
  ; 1578,49 -> 1561,170
  (road city-loc-122 city-loc-209)
  (= (road-length city-loc-122 city-loc-209) 13)
  ; 1561,170 -> 1673,109
  (road city-loc-209 city-loc-169)
  (= (road-length city-loc-209 city-loc-169) 13)
  ; 1673,109 -> 1561,170
  (road city-loc-169 city-loc-209)
  (= (road-length city-loc-169 city-loc-209) 13)
  ; 1330,242 -> 1299,117
  (road city-loc-210 city-loc-85)
  (= (road-length city-loc-210 city-loc-85) 13)
  ; 1299,117 -> 1330,242
  (road city-loc-85 city-loc-210)
  (= (road-length city-loc-85 city-loc-210) 13)
  ; 1330,242 -> 1461,212
  (road city-loc-210 city-loc-118)
  (= (road-length city-loc-210 city-loc-118) 14)
  ; 1461,212 -> 1330,242
  (road city-loc-118 city-loc-210)
  (= (road-length city-loc-118 city-loc-210) 14)
  ; 1827,1077 -> 1916,1134
  (road city-loc-211 city-loc-42)
  (= (road-length city-loc-211 city-loc-42) 11)
  ; 1916,1134 -> 1827,1077
  (road city-loc-42 city-loc-211)
  (= (road-length city-loc-42 city-loc-211) 11)
  ; 1827,1077 -> 1727,1109
  (road city-loc-211 city-loc-177)
  (= (road-length city-loc-211 city-loc-177) 11)
  ; 1727,1109 -> 1827,1077
  (road city-loc-177 city-loc-211)
  (= (road-length city-loc-177 city-loc-211) 11)
  ; 1193,1833 -> 1183,1952
  (road city-loc-213 city-loc-22)
  (= (road-length city-loc-213 city-loc-22) 12)
  ; 1183,1952 -> 1193,1833
  (road city-loc-22 city-loc-213)
  (= (road-length city-loc-22 city-loc-213) 12)
  ; 1193,1833 -> 1084,1887
  (road city-loc-213 city-loc-93)
  (= (road-length city-loc-213 city-loc-93) 13)
  ; 1084,1887 -> 1193,1833
  (road city-loc-93 city-loc-213)
  (= (road-length city-loc-93 city-loc-213) 13)
  ; 1193,1833 -> 1307,1755
  (road city-loc-213 city-loc-123)
  (= (road-length city-loc-213 city-loc-123) 14)
  ; 1307,1755 -> 1193,1833
  (road city-loc-123 city-loc-213)
  (= (road-length city-loc-123 city-loc-213) 14)
  ; 1123,504 -> 984,575
  (road city-loc-214 city-loc-127)
  (= (road-length city-loc-214 city-loc-127) 16)
  ; 984,575 -> 1123,504
  (road city-loc-127 city-loc-214)
  (= (road-length city-loc-127 city-loc-214) 16)
  ; 1123,504 -> 1181,400
  (road city-loc-214 city-loc-132)
  (= (road-length city-loc-214 city-loc-132) 12)
  ; 1181,400 -> 1123,504
  (road city-loc-132 city-loc-214)
  (= (road-length city-loc-132 city-loc-214) 12)
  ; 1123,504 -> 1203,579
  (road city-loc-214 city-loc-141)
  (= (road-length city-loc-214 city-loc-141) 11)
  ; 1203,579 -> 1123,504
  (road city-loc-141 city-loc-214)
  (= (road-length city-loc-141 city-loc-214) 11)
  ; 831,2218 -> 705,2242
  (road city-loc-215 city-loc-21)
  (= (road-length city-loc-215 city-loc-21) 13)
  ; 705,2242 -> 831,2218
  (road city-loc-21 city-loc-215)
  (= (road-length city-loc-21 city-loc-215) 13)
  ; 831,2218 -> 919,2121
  (road city-loc-215 city-loc-195)
  (= (road-length city-loc-215 city-loc-195) 14)
  ; 919,2121 -> 831,2218
  (road city-loc-195 city-loc-215)
  (= (road-length city-loc-195 city-loc-215) 14)
  ; 1120,862 -> 973,863
  (road city-loc-216 city-loc-16)
  (= (road-length city-loc-216 city-loc-16) 15)
  ; 973,863 -> 1120,862
  (road city-loc-16 city-loc-216)
  (= (road-length city-loc-16 city-loc-216) 15)
  ; 1120,862 -> 1265,869
  (road city-loc-216 city-loc-149)
  (= (road-length city-loc-216 city-loc-149) 15)
  ; 1265,869 -> 1120,862
  (road city-loc-149 city-loc-216)
  (= (road-length city-loc-149 city-loc-216) 15)
  ; 1120,862 -> 1134,972
  (road city-loc-216 city-loc-164)
  (= (road-length city-loc-216 city-loc-164) 12)
  ; 1134,972 -> 1120,862
  (road city-loc-164 city-loc-216)
  (= (road-length city-loc-164 city-loc-216) 12)
  ; 1120,862 -> 1067,771
  (road city-loc-216 city-loc-182)
  (= (road-length city-loc-216 city-loc-182) 11)
  ; 1067,771 -> 1120,862
  (road city-loc-182 city-loc-216)
  (= (road-length city-loc-182 city-loc-216) 11)
  ; 1424,1923 -> 1524,1959
  (road city-loc-217 city-loc-69)
  (= (road-length city-loc-217 city-loc-69) 11)
  ; 1524,1959 -> 1424,1923
  (road city-loc-69 city-loc-217)
  (= (road-length city-loc-69 city-loc-217) 11)
  ; 1424,1923 -> 1404,1804
  (road city-loc-217 city-loc-112)
  (= (road-length city-loc-217 city-loc-112) 13)
  ; 1404,1804 -> 1424,1923
  (road city-loc-112 city-loc-217)
  (= (road-length city-loc-112 city-loc-217) 13)
  ; 1424,1923 -> 1365,2023
  (road city-loc-217 city-loc-129)
  (= (road-length city-loc-217 city-loc-129) 12)
  ; 1365,2023 -> 1424,1923
  (road city-loc-129 city-loc-217)
  (= (road-length city-loc-129 city-loc-217) 12)
  ; 2232,1269 -> 2179,1124
  (road city-loc-218 city-loc-78)
  (= (road-length city-loc-218 city-loc-78) 16)
  ; 2179,1124 -> 2232,1269
  (road city-loc-78 city-loc-218)
  (= (road-length city-loc-78 city-loc-218) 16)
  ; 2232,1269 -> 2123,1215
  (road city-loc-218 city-loc-204)
  (= (road-length city-loc-218 city-loc-204) 13)
  ; 2123,1215 -> 2232,1269
  (road city-loc-204 city-loc-218)
  (= (road-length city-loc-204 city-loc-218) 13)
  ; 1740,2216 -> 1633,2236
  (road city-loc-219 city-loc-64)
  (= (road-length city-loc-219 city-loc-64) 11)
  ; 1633,2236 -> 1740,2216
  (road city-loc-64 city-loc-219)
  (= (road-length city-loc-64 city-loc-219) 11)
  ; 2002,1577 -> 1896,1676
  (road city-loc-220 city-loc-63)
  (= (road-length city-loc-220 city-loc-63) 15)
  ; 1896,1676 -> 2002,1577
  (road city-loc-63 city-loc-220)
  (= (road-length city-loc-63 city-loc-220) 15)
  ; 2002,1577 -> 1913,1450
  (road city-loc-220 city-loc-171)
  (= (road-length city-loc-220 city-loc-171) 16)
  ; 1913,1450 -> 2002,1577
  (road city-loc-171 city-loc-220)
  (= (road-length city-loc-171 city-loc-220) 16)
  ; 1436,1131 -> 1349,1236
  (road city-loc-221 city-loc-10)
  (= (road-length city-loc-221 city-loc-10) 14)
  ; 1349,1236 -> 1436,1131
  (road city-loc-10 city-loc-221)
  (= (road-length city-loc-10 city-loc-221) 14)
  ; 1436,1131 -> 1570,1060
  (road city-loc-221 city-loc-173)
  (= (road-length city-loc-221 city-loc-173) 16)
  ; 1570,1060 -> 1436,1131
  (road city-loc-173 city-loc-221)
  (= (road-length city-loc-173 city-loc-221) 16)
  ; 1436,1131 -> 1408,1006
  (road city-loc-221 city-loc-191)
  (= (road-length city-loc-221 city-loc-191) 13)
  ; 1408,1006 -> 1436,1131
  (road city-loc-191 city-loc-221)
  (= (road-length city-loc-191 city-loc-221) 13)
  ; 974,145 -> 946,28
  (road city-loc-222 city-loc-24)
  (= (road-length city-loc-222 city-loc-24) 12)
  ; 946,28 -> 974,145
  (road city-loc-24 city-loc-222)
  (= (road-length city-loc-24 city-loc-222) 12)
  ; 974,145 -> 917,264
  (road city-loc-222 city-loc-67)
  (= (road-length city-loc-222 city-loc-67) 14)
  ; 917,264 -> 974,145
  (road city-loc-67 city-loc-222)
  (= (road-length city-loc-67 city-loc-222) 14)
  ; 974,145 -> 874,136
  (road city-loc-222 city-loc-199)
  (= (road-length city-loc-222 city-loc-199) 10)
  ; 874,136 -> 974,145
  (road city-loc-199 city-loc-222)
  (= (road-length city-loc-199 city-loc-222) 10)
  ; 1750,1369 -> 1640,1342
  (road city-loc-223 city-loc-71)
  (= (road-length city-loc-223 city-loc-71) 12)
  ; 1640,1342 -> 1750,1369
  (road city-loc-71 city-loc-223)
  (= (road-length city-loc-71 city-loc-223) 12)
  ; 1750,1369 -> 1656,1467
  (road city-loc-223 city-loc-192)
  (= (road-length city-loc-223 city-loc-192) 14)
  ; 1656,1467 -> 1750,1369
  (road city-loc-192 city-loc-223)
  (= (road-length city-loc-192 city-loc-223) 14)
  ; 966,1169 -> 827,1147
  (road city-loc-224 city-loc-44)
  (= (road-length city-loc-224 city-loc-44) 15)
  ; 827,1147 -> 966,1169
  (road city-loc-44 city-loc-224)
  (= (road-length city-loc-44 city-loc-224) 15)
  ; 966,1169 -> 975,1278
  (road city-loc-224 city-loc-202)
  (= (road-length city-loc-224 city-loc-202) 11)
  ; 975,1278 -> 966,1169
  (road city-loc-202 city-loc-224)
  (= (road-length city-loc-202 city-loc-224) 11)
  ; 1534,1834 -> 1680,1813
  (road city-loc-225 city-loc-6)
  (= (road-length city-loc-225 city-loc-6) 15)
  ; 1680,1813 -> 1534,1834
  (road city-loc-6 city-loc-225)
  (= (road-length city-loc-6 city-loc-225) 15)
  ; 1534,1834 -> 1617,1897
  (road city-loc-225 city-loc-14)
  (= (road-length city-loc-225 city-loc-14) 11)
  ; 1617,1897 -> 1534,1834
  (road city-loc-14 city-loc-225)
  (= (road-length city-loc-14 city-loc-225) 11)
  ; 1534,1834 -> 1524,1959
  (road city-loc-225 city-loc-69)
  (= (road-length city-loc-225 city-loc-69) 13)
  ; 1524,1959 -> 1534,1834
  (road city-loc-69 city-loc-225)
  (= (road-length city-loc-69 city-loc-225) 13)
  ; 1534,1834 -> 1492,1731
  (road city-loc-225 city-loc-87)
  (= (road-length city-loc-225 city-loc-87) 12)
  ; 1492,1731 -> 1534,1834
  (road city-loc-87 city-loc-225)
  (= (road-length city-loc-87 city-loc-225) 12)
  ; 1534,1834 -> 1404,1804
  (road city-loc-225 city-loc-112)
  (= (road-length city-loc-225 city-loc-112) 14)
  ; 1404,1804 -> 1534,1834
  (road city-loc-112 city-loc-225)
  (= (road-length city-loc-112 city-loc-225) 14)
  ; 1534,1834 -> 1596,1702
  (road city-loc-225 city-loc-186)
  (= (road-length city-loc-225 city-loc-186) 15)
  ; 1596,1702 -> 1534,1834
  (road city-loc-186 city-loc-225)
  (= (road-length city-loc-186 city-loc-225) 15)
  ; 1534,1834 -> 1424,1923
  (road city-loc-225 city-loc-217)
  (= (road-length city-loc-225 city-loc-217) 15)
  ; 1424,1923 -> 1534,1834
  (road city-loc-217 city-loc-225)
  (= (road-length city-loc-217 city-loc-225) 15)
  ; 819,1685 -> 702,1593
  (road city-loc-226 city-loc-76)
  (= (road-length city-loc-226 city-loc-76) 15)
  ; 702,1593 -> 819,1685
  (road city-loc-76 city-loc-226)
  (= (road-length city-loc-76 city-loc-226) 15)
  ; 819,1685 -> 946,1632
  (road city-loc-226 city-loc-143)
  (= (road-length city-loc-226 city-loc-143) 14)
  ; 946,1632 -> 819,1685
  (road city-loc-143 city-loc-226)
  (= (road-length city-loc-143 city-loc-226) 14)
  ; 243,119 -> 330,210
  (road city-loc-227 city-loc-84)
  (= (road-length city-loc-227 city-loc-84) 13)
  ; 330,210 -> 243,119
  (road city-loc-84 city-loc-227)
  (= (road-length city-loc-84 city-loc-227) 13)
  ; 243,119 -> 364,39
  (road city-loc-227 city-loc-152)
  (= (road-length city-loc-227 city-loc-152) 15)
  ; 364,39 -> 243,119
  (road city-loc-152 city-loc-227)
  (= (road-length city-loc-152 city-loc-227) 15)
  ; 1553,1398 -> 1455,1438
  (road city-loc-228 city-loc-8)
  (= (road-length city-loc-228 city-loc-8) 11)
  ; 1455,1438 -> 1553,1398
  (road city-loc-8 city-loc-228)
  (= (road-length city-loc-8 city-loc-228) 11)
  ; 1553,1398 -> 1640,1342
  (road city-loc-228 city-loc-71)
  (= (road-length city-loc-228 city-loc-71) 11)
  ; 1640,1342 -> 1553,1398
  (road city-loc-71 city-loc-228)
  (= (road-length city-loc-71 city-loc-228) 11)
  ; 1553,1398 -> 1494,1293
  (road city-loc-228 city-loc-126)
  (= (road-length city-loc-228 city-loc-126) 12)
  ; 1494,1293 -> 1553,1398
  (road city-loc-126 city-loc-228)
  (= (road-length city-loc-126 city-loc-228) 12)
  ; 1553,1398 -> 1656,1467
  (road city-loc-228 city-loc-192)
  (= (road-length city-loc-228 city-loc-192) 13)
  ; 1656,1467 -> 1553,1398
  (road city-loc-192 city-loc-228)
  (= (road-length city-loc-192 city-loc-228) 13)
  ; 496,1183 -> 637,1210
  (road city-loc-229 city-loc-28)
  (= (road-length city-loc-229 city-loc-28) 15)
  ; 637,1210 -> 496,1183
  (road city-loc-28 city-loc-229)
  (= (road-length city-loc-28 city-loc-229) 15)
  ; 496,1183 -> 571,1293
  (road city-loc-229 city-loc-134)
  (= (road-length city-loc-229 city-loc-134) 14)
  ; 571,1293 -> 496,1183
  (road city-loc-134 city-loc-229)
  (= (road-length city-loc-134 city-loc-229) 14)
  ; 494,1915 -> 360,1925
  (road city-loc-230 city-loc-170)
  (= (road-length city-loc-230 city-loc-170) 14)
  ; 360,1925 -> 494,1915
  (road city-loc-170 city-loc-230)
  (= (road-length city-loc-170 city-loc-230) 14)
  ; 149,730 -> 127,627
  (road city-loc-231 city-loc-74)
  (= (road-length city-loc-231 city-loc-74) 11)
  ; 127,627 -> 149,730
  (road city-loc-74 city-loc-231)
  (= (road-length city-loc-74 city-loc-231) 11)
  ; 149,730 -> 91,859
  (road city-loc-231 city-loc-80)
  (= (road-length city-loc-231 city-loc-80) 15)
  ; 91,859 -> 149,730
  (road city-loc-80 city-loc-231)
  (= (road-length city-loc-80 city-loc-231) 15)
  ; 311,775 -> 388,847
  (road city-loc-232 city-loc-41)
  (= (road-length city-loc-232 city-loc-41) 11)
  ; 388,847 -> 311,775
  (road city-loc-41 city-loc-232)
  (= (road-length city-loc-41 city-loc-232) 11)
  ; 311,775 -> 344,665
  (road city-loc-232 city-loc-103)
  (= (road-length city-loc-232 city-loc-103) 12)
  ; 344,665 -> 311,775
  (road city-loc-103 city-loc-232)
  (= (road-length city-loc-103 city-loc-232) 12)
  ; 444,700 -> 344,665
  (road city-loc-233 city-loc-103)
  (= (road-length city-loc-233 city-loc-103) 11)
  ; 344,665 -> 444,700
  (road city-loc-103 city-loc-233)
  (= (road-length city-loc-103 city-loc-233) 11)
  ; 444,700 -> 564,608
  (road city-loc-233 city-loc-113)
  (= (road-length city-loc-233 city-loc-113) 16)
  ; 564,608 -> 444,700
  (road city-loc-113 city-loc-233)
  (= (road-length city-loc-113 city-loc-233) 16)
  ; 444,700 -> 464,570
  (road city-loc-233 city-loc-135)
  (= (road-length city-loc-233 city-loc-135) 14)
  ; 464,570 -> 444,700
  (road city-loc-135 city-loc-233)
  (= (road-length city-loc-135 city-loc-233) 14)
  ; 444,700 -> 548,750
  (road city-loc-233 city-loc-159)
  (= (road-length city-loc-233 city-loc-159) 12)
  ; 548,750 -> 444,700
  (road city-loc-159 city-loc-233)
  (= (road-length city-loc-159 city-loc-233) 12)
  ; 444,700 -> 311,775
  (road city-loc-233 city-loc-232)
  (= (road-length city-loc-233 city-loc-232) 16)
  ; 311,775 -> 444,700
  (road city-loc-232 city-loc-233)
  (= (road-length city-loc-232 city-loc-233) 16)
  ; 754,1798 -> 856,1862
  (road city-loc-234 city-loc-18)
  (= (road-length city-loc-234 city-loc-18) 12)
  ; 856,1862 -> 754,1798
  (road city-loc-18 city-loc-234)
  (= (road-length city-loc-18 city-loc-234) 12)
  ; 754,1798 -> 642,1798
  (road city-loc-234 city-loc-66)
  (= (road-length city-loc-234 city-loc-66) 12)
  ; 642,1798 -> 754,1798
  (road city-loc-66 city-loc-234)
  (= (road-length city-loc-66 city-loc-234) 12)
  ; 754,1798 -> 678,1932
  (road city-loc-234 city-loc-155)
  (= (road-length city-loc-234 city-loc-155) 16)
  ; 678,1932 -> 754,1798
  (road city-loc-155 city-loc-234)
  (= (road-length city-loc-155 city-loc-234) 16)
  ; 754,1798 -> 819,1685
  (road city-loc-234 city-loc-226)
  (= (road-length city-loc-234 city-loc-226) 13)
  ; 819,1685 -> 754,1798
  (road city-loc-226 city-loc-234)
  (= (road-length city-loc-226 city-loc-234) 13)
  ; 2029,517 -> 1898,564
  (road city-loc-235 city-loc-56)
  (= (road-length city-loc-235 city-loc-56) 14)
  ; 1898,564 -> 2029,517
  (road city-loc-56 city-loc-235)
  (= (road-length city-loc-56 city-loc-235) 14)
  ; 2029,517 -> 1917,436
  (road city-loc-235 city-loc-90)
  (= (road-length city-loc-235 city-loc-90) 14)
  ; 1917,436 -> 2029,517
  (road city-loc-90 city-loc-235)
  (= (road-length city-loc-90 city-loc-235) 14)
  ; 2029,517 -> 2084,406
  (road city-loc-235 city-loc-120)
  (= (road-length city-loc-235 city-loc-120) 13)
  ; 2084,406 -> 2029,517
  (road city-loc-120 city-loc-235)
  (= (road-length city-loc-120 city-loc-235) 13)
  ; 28,1363 -> 169,1391
  (road city-loc-236 city-loc-140)
  (= (road-length city-loc-236 city-loc-140) 15)
  ; 169,1391 -> 28,1363
  (road city-loc-140 city-loc-236)
  (= (road-length city-loc-140 city-loc-236) 15)
  ; 1476,513 -> 1382,579
  (road city-loc-237 city-loc-1)
  (= (road-length city-loc-237 city-loc-1) 12)
  ; 1382,579 -> 1476,513
  (road city-loc-1 city-loc-237)
  (= (road-length city-loc-1 city-loc-237) 12)
  ; 1476,513 -> 1352,472
  (road city-loc-237 city-loc-107)
  (= (road-length city-loc-237 city-loc-107) 14)
  ; 1352,472 -> 1476,513
  (road city-loc-107 city-loc-237)
  (= (road-length city-loc-107 city-loc-237) 14)
  ; 1476,513 -> 1603,482
  (road city-loc-237 city-loc-208)
  (= (road-length city-loc-237 city-loc-208) 14)
  ; 1603,482 -> 1476,513
  (road city-loc-208 city-loc-237)
  (= (road-length city-loc-208 city-loc-237) 14)
  ; 39,966 -> 193,965
  (road city-loc-238 city-loc-53)
  (= (road-length city-loc-238 city-loc-53) 16)
  ; 193,965 -> 39,966
  (road city-loc-53 city-loc-238)
  (= (road-length city-loc-53 city-loc-238) 16)
  ; 39,966 -> 91,859
  (road city-loc-238 city-loc-80)
  (= (road-length city-loc-238 city-loc-80) 12)
  ; 91,859 -> 39,966
  (road city-loc-80 city-loc-238)
  (= (road-length city-loc-80 city-loc-238) 12)
  ; 196,828 -> 193,965
  (road city-loc-239 city-loc-53)
  (= (road-length city-loc-239 city-loc-53) 14)
  ; 193,965 -> 196,828
  (road city-loc-53 city-loc-239)
  (= (road-length city-loc-53 city-loc-239) 14)
  ; 196,828 -> 91,859
  (road city-loc-239 city-loc-80)
  (= (road-length city-loc-239 city-loc-80) 11)
  ; 91,859 -> 196,828
  (road city-loc-80 city-loc-239)
  (= (road-length city-loc-80 city-loc-239) 11)
  ; 196,828 -> 149,730
  (road city-loc-239 city-loc-231)
  (= (road-length city-loc-239 city-loc-231) 11)
  ; 149,730 -> 196,828
  (road city-loc-231 city-loc-239)
  (= (road-length city-loc-231 city-loc-239) 11)
  ; 196,828 -> 311,775
  (road city-loc-239 city-loc-232)
  (= (road-length city-loc-239 city-loc-232) 13)
  ; 311,775 -> 196,828
  (road city-loc-232 city-loc-239)
  (= (road-length city-loc-232 city-loc-239) 13)
  ; 2103,1556 -> 2188,1640
  (road city-loc-240 city-loc-9)
  (= (road-length city-loc-240 city-loc-9) 12)
  ; 2188,1640 -> 2103,1556
  (road city-loc-9 city-loc-240)
  (= (road-length city-loc-9 city-loc-240) 12)
  ; 2103,1556 -> 2158,1452
  (road city-loc-240 city-loc-168)
  (= (road-length city-loc-240 city-loc-168) 12)
  ; 2158,1452 -> 2103,1556
  (road city-loc-168 city-loc-240)
  (= (road-length city-loc-168 city-loc-240) 12)
  ; 2103,1556 -> 2002,1577
  (road city-loc-240 city-loc-220)
  (= (road-length city-loc-240 city-loc-220) 11)
  ; 2002,1577 -> 2103,1556
  (road city-loc-220 city-loc-240)
  (= (road-length city-loc-220 city-loc-240) 11)
  ; 50,539 -> 127,627
  (road city-loc-241 city-loc-74)
  (= (road-length city-loc-241 city-loc-74) 12)
  ; 127,627 -> 50,539
  (road city-loc-74 city-loc-241)
  (= (road-length city-loc-74 city-loc-241) 12)
  ; 50,539 -> 12,633
  (road city-loc-241 city-loc-151)
  (= (road-length city-loc-241 city-loc-151) 11)
  ; 12,633 -> 50,539
  (road city-loc-151 city-loc-241)
  (= (road-length city-loc-151 city-loc-241) 11)
  ; 50,539 -> 125,453
  (road city-loc-241 city-loc-178)
  (= (road-length city-loc-241 city-loc-178) 12)
  ; 125,453 -> 50,539
  (road city-loc-178 city-loc-241)
  (= (road-length city-loc-178 city-loc-241) 12)
  ; 2177,2137 -> 2214,2231
  (road city-loc-242 city-loc-49)
  (= (road-length city-loc-242 city-loc-49) 11)
  ; 2214,2231 -> 2177,2137
  (road city-loc-49 city-loc-242)
  (= (road-length city-loc-49 city-loc-242) 11)
  ; 2177,2137 -> 2102,2206
  (road city-loc-242 city-loc-116)
  (= (road-length city-loc-242 city-loc-116) 11)
  ; 2102,2206 -> 2177,2137
  (road city-loc-116 city-loc-242)
  (= (road-length city-loc-116 city-loc-242) 11)
  ; 1817,187 -> 1693,214
  (road city-loc-243 city-loc-60)
  (= (road-length city-loc-243 city-loc-60) 13)
  ; 1693,214 -> 1817,187
  (road city-loc-60 city-loc-243)
  (= (road-length city-loc-60 city-loc-243) 13)
  ; 1817,187 -> 1782,86
  (road city-loc-243 city-loc-188)
  (= (road-length city-loc-243 city-loc-188) 11)
  ; 1782,86 -> 1817,187
  (road city-loc-188 city-loc-243)
  (= (road-length city-loc-188 city-loc-243) 11)
  ; 609,2208 -> 511,2143
  (road city-loc-244 city-loc-3)
  (= (road-length city-loc-244 city-loc-3) 12)
  ; 511,2143 -> 609,2208
  (road city-loc-3 city-loc-244)
  (= (road-length city-loc-3 city-loc-244) 12)
  ; 609,2208 -> 705,2242
  (road city-loc-244 city-loc-21)
  (= (road-length city-loc-244 city-loc-21) 11)
  ; 705,2242 -> 609,2208
  (road city-loc-21 city-loc-244)
  (= (road-length city-loc-21 city-loc-244) 11)
  ; 609,2208 -> 682,2123
  (road city-loc-244 city-loc-97)
  (= (road-length city-loc-244 city-loc-97) 12)
  ; 682,2123 -> 609,2208
  (road city-loc-97 city-loc-244)
  (= (road-length city-loc-97 city-loc-244) 12)
  ; 1844,2204 -> 1740,2216
  (road city-loc-245 city-loc-219)
  (= (road-length city-loc-245 city-loc-219) 11)
  ; 1740,2216 -> 1844,2204
  (road city-loc-219 city-loc-245)
  (= (road-length city-loc-219 city-loc-245) 11)
  ; 2041,307 -> 2140,200
  (road city-loc-246 city-loc-31)
  (= (road-length city-loc-246 city-loc-31) 15)
  ; 2140,200 -> 2041,307
  (road city-loc-31 city-loc-246)
  (= (road-length city-loc-31 city-loc-246) 15)
  ; 2041,307 -> 2084,406
  (road city-loc-246 city-loc-120)
  (= (road-length city-loc-246 city-loc-120) 11)
  ; 2084,406 -> 2041,307
  (road city-loc-120 city-loc-246)
  (= (road-length city-loc-120 city-loc-246) 11)
  ; 2041,307 -> 1900,323
  (road city-loc-246 city-loc-136)
  (= (road-length city-loc-246 city-loc-136) 15)
  ; 1900,323 -> 2041,307
  (road city-loc-136 city-loc-246)
  (= (road-length city-loc-136 city-loc-246) 15)
  ; 2041,307 -> 1995,209
  (road city-loc-246 city-loc-165)
  (= (road-length city-loc-246 city-loc-165) 11)
  ; 1995,209 -> 2041,307
  (road city-loc-165 city-loc-246)
  (= (road-length city-loc-165 city-loc-246) 11)
  ; 1373,1353 -> 1455,1438
  (road city-loc-247 city-loc-8)
  (= (road-length city-loc-247 city-loc-8) 12)
  ; 1455,1438 -> 1373,1353
  (road city-loc-8 city-loc-247)
  (= (road-length city-loc-8 city-loc-247) 12)
  ; 1373,1353 -> 1349,1236
  (road city-loc-247 city-loc-10)
  (= (road-length city-loc-247 city-loc-10) 12)
  ; 1349,1236 -> 1373,1353
  (road city-loc-10 city-loc-247)
  (= (road-length city-loc-10 city-loc-247) 12)
  ; 1373,1353 -> 1243,1407
  (road city-loc-247 city-loc-95)
  (= (road-length city-loc-247 city-loc-95) 15)
  ; 1243,1407 -> 1373,1353
  (road city-loc-95 city-loc-247)
  (= (road-length city-loc-95 city-loc-247) 15)
  ; 1373,1353 -> 1494,1293
  (road city-loc-247 city-loc-126)
  (= (road-length city-loc-247 city-loc-126) 14)
  ; 1494,1293 -> 1373,1353
  (road city-loc-126 city-loc-247)
  (= (road-length city-loc-126 city-loc-247) 14)
  ; 1082,412 -> 946,471
  (road city-loc-248 city-loc-26)
  (= (road-length city-loc-248 city-loc-26) 15)
  ; 946,471 -> 1082,412
  (road city-loc-26 city-loc-248)
  (= (road-length city-loc-26 city-loc-248) 15)
  ; 1082,412 -> 1181,400
  (road city-loc-248 city-loc-132)
  (= (road-length city-loc-248 city-loc-132) 10)
  ; 1181,400 -> 1082,412
  (road city-loc-132 city-loc-248)
  (= (road-length city-loc-132 city-loc-248) 10)
  ; 1082,412 -> 1055,306
  (road city-loc-248 city-loc-142)
  (= (road-length city-loc-248 city-loc-142) 11)
  ; 1055,306 -> 1082,412
  (road city-loc-142 city-loc-248)
  (= (road-length city-loc-142 city-loc-248) 11)
  ; 1082,412 -> 1123,504
  (road city-loc-248 city-loc-214)
  (= (road-length city-loc-248 city-loc-214) 11)
  ; 1123,504 -> 1082,412
  (road city-loc-214 city-loc-248)
  (= (road-length city-loc-214 city-loc-248) 11)
  ; 205,2220 -> 54,2225
  (road city-loc-249 city-loc-20)
  (= (road-length city-loc-249 city-loc-20) 16)
  ; 54,2225 -> 205,2220
  (road city-loc-20 city-loc-249)
  (= (road-length city-loc-20 city-loc-249) 16)
  ; 205,2220 -> 86,2126
  (road city-loc-249 city-loc-82)
  (= (road-length city-loc-249 city-loc-82) 16)
  ; 86,2126 -> 205,2220
  (road city-loc-82 city-loc-249)
  (= (road-length city-loc-82 city-loc-249) 16)
  ; 137,209 -> 215,325
  (road city-loc-250 city-loc-37)
  (= (road-length city-loc-250 city-loc-37) 14)
  ; 215,325 -> 137,209
  (road city-loc-37 city-loc-250)
  (= (road-length city-loc-37 city-loc-250) 14)
  ; 137,209 -> 7,124
  (road city-loc-250 city-loc-157)
  (= (road-length city-loc-250 city-loc-157) 16)
  ; 7,124 -> 137,209
  (road city-loc-157 city-loc-250)
  (= (road-length city-loc-157 city-loc-250) 16)
  ; 137,209 -> 24,295
  (road city-loc-250 city-loc-212)
  (= (road-length city-loc-250 city-loc-212) 15)
  ; 24,295 -> 137,209
  (road city-loc-212 city-loc-250)
  (= (road-length city-loc-212 city-loc-250) 15)
  ; 137,209 -> 243,119
  (road city-loc-250 city-loc-227)
  (= (road-length city-loc-250 city-loc-227) 14)
  ; 243,119 -> 137,209
  (road city-loc-227 city-loc-250)
  (= (road-length city-loc-227 city-loc-250) 14)
  ; 620,2042 -> 511,2143
  (road city-loc-251 city-loc-3)
  (= (road-length city-loc-251 city-loc-3) 15)
  ; 511,2143 -> 620,2042
  (road city-loc-3 city-loc-251)
  (= (road-length city-loc-3 city-loc-251) 15)
  ; 620,2042 -> 682,2123
  (road city-loc-251 city-loc-97)
  (= (road-length city-loc-251 city-loc-97) 11)
  ; 682,2123 -> 620,2042
  (road city-loc-97 city-loc-251)
  (= (road-length city-loc-97 city-loc-251) 11)
  ; 620,2042 -> 678,1932
  (road city-loc-251 city-loc-155)
  (= (road-length city-loc-251 city-loc-155) 13)
  ; 678,1932 -> 620,2042
  (road city-loc-155 city-loc-251)
  (= (road-length city-loc-155 city-loc-251) 13)
  ; 1898,110 -> 2045,79
  (road city-loc-252 city-loc-119)
  (= (road-length city-loc-252 city-loc-119) 15)
  ; 2045,79 -> 1898,110
  (road city-loc-119 city-loc-252)
  (= (road-length city-loc-119 city-loc-252) 15)
  ; 1898,110 -> 1995,209
  (road city-loc-252 city-loc-165)
  (= (road-length city-loc-252 city-loc-165) 14)
  ; 1995,209 -> 1898,110
  (road city-loc-165 city-loc-252)
  (= (road-length city-loc-165 city-loc-252) 14)
  ; 1898,110 -> 1782,86
  (road city-loc-252 city-loc-188)
  (= (road-length city-loc-252 city-loc-188) 12)
  ; 1782,86 -> 1898,110
  (road city-loc-188 city-loc-252)
  (= (road-length city-loc-188 city-loc-252) 12)
  ; 1898,110 -> 1817,187
  (road city-loc-252 city-loc-243)
  (= (road-length city-loc-252 city-loc-243) 12)
  ; 1817,187 -> 1898,110
  (road city-loc-243 city-loc-252)
  (= (road-length city-loc-243 city-loc-252) 12)
  ; 1113,1251 -> 1113,1351
  (road city-loc-253 city-loc-15)
  (= (road-length city-loc-253 city-loc-15) 10)
  ; 1113,1351 -> 1113,1251
  (road city-loc-15 city-loc-253)
  (= (road-length city-loc-15 city-loc-253) 10)
  ; 1113,1251 -> 1190,1131
  (road city-loc-253 city-loc-32)
  (= (road-length city-loc-253 city-loc-32) 15)
  ; 1190,1131 -> 1113,1251
  (road city-loc-32 city-loc-253)
  (= (road-length city-loc-32 city-loc-253) 15)
  ; 1113,1251 -> 1213,1265
  (road city-loc-253 city-loc-198)
  (= (road-length city-loc-253 city-loc-198) 11)
  ; 1213,1265 -> 1113,1251
  (road city-loc-198 city-loc-253)
  (= (road-length city-loc-198 city-loc-253) 11)
  ; 1113,1251 -> 975,1278
  (road city-loc-253 city-loc-202)
  (= (road-length city-loc-253 city-loc-202) 15)
  ; 975,1278 -> 1113,1251
  (road city-loc-202 city-loc-253)
  (= (road-length city-loc-202 city-loc-253) 15)
  ; 990,1971 -> 959,1861
  (road city-loc-254 city-loc-4)
  (= (road-length city-loc-254 city-loc-4) 12)
  ; 959,1861 -> 990,1971
  (road city-loc-4 city-loc-254)
  (= (road-length city-loc-4 city-loc-254) 12)
  ; 990,1971 -> 1090,2020
  (road city-loc-254 city-loc-45)
  (= (road-length city-loc-254 city-loc-45) 12)
  ; 1090,2020 -> 990,1971
  (road city-loc-45 city-loc-254)
  (= (road-length city-loc-45 city-loc-254) 12)
  ; 990,1971 -> 1084,1887
  (road city-loc-254 city-loc-93)
  (= (road-length city-loc-254 city-loc-93) 13)
  ; 1084,1887 -> 990,1971
  (road city-loc-93 city-loc-254)
  (= (road-length city-loc-93 city-loc-254) 13)
  ; 990,1971 -> 892,2018
  (road city-loc-254 city-loc-158)
  (= (road-length city-loc-254 city-loc-158) 11)
  ; 892,2018 -> 990,1971
  (road city-loc-158 city-loc-254)
  (= (road-length city-loc-158 city-loc-254) 11)
  ; 1660,2135 -> 1776,2046
  (road city-loc-255 city-loc-5)
  (= (road-length city-loc-255 city-loc-5) 15)
  ; 1776,2046 -> 1660,2135
  (road city-loc-5 city-loc-255)
  (= (road-length city-loc-5 city-loc-255) 15)
  ; 1660,2135 -> 1523,2206
  (road city-loc-255 city-loc-19)
  (= (road-length city-loc-255 city-loc-19) 16)
  ; 1523,2206 -> 1660,2135
  (road city-loc-19 city-loc-255)
  (= (road-length city-loc-19 city-loc-255) 16)
  ; 1660,2135 -> 1633,2236
  (road city-loc-255 city-loc-64)
  (= (road-length city-loc-255 city-loc-64) 11)
  ; 1633,2236 -> 1660,2135
  (road city-loc-64 city-loc-255)
  (= (road-length city-loc-64 city-loc-255) 11)
  ; 1660,2135 -> 1619,2033
  (road city-loc-255 city-loc-137)
  (= (road-length city-loc-255 city-loc-137) 11)
  ; 1619,2033 -> 1660,2135
  (road city-loc-137 city-loc-255)
  (= (road-length city-loc-137 city-loc-255) 11)
  ; 1660,2135 -> 1740,2216
  (road city-loc-255 city-loc-219)
  (= (road-length city-loc-255 city-loc-219) 12)
  ; 1740,2216 -> 1660,2135
  (road city-loc-219 city-loc-255)
  (= (road-length city-loc-219 city-loc-255) 12)
  ; 1802,625 -> 1711,683
  (road city-loc-256 city-loc-7)
  (= (road-length city-loc-256 city-loc-7) 11)
  ; 1711,683 -> 1802,625
  (road city-loc-7 city-loc-256)
  (= (road-length city-loc-7 city-loc-256) 11)
  ; 1802,625 -> 1898,564
  (road city-loc-256 city-loc-56)
  (= (road-length city-loc-256 city-loc-56) 12)
  ; 1898,564 -> 1802,625
  (road city-loc-56 city-loc-256)
  (= (road-length city-loc-56 city-loc-256) 12)
  ; 2226,320 -> 2140,200
  (road city-loc-257 city-loc-31)
  (= (road-length city-loc-257 city-loc-31) 15)
  ; 2140,200 -> 2226,320
  (road city-loc-31 city-loc-257)
  (= (road-length city-loc-31 city-loc-257) 15)
  ; 2226,320 -> 2215,440
  (road city-loc-257 city-loc-166)
  (= (road-length city-loc-257 city-loc-166) 13)
  ; 2215,440 -> 2226,320
  (road city-loc-166 city-loc-257)
  (= (road-length city-loc-166 city-loc-257) 13)
  ; 416,1425 -> 560,1473
  (road city-loc-258 city-loc-48)
  (= (road-length city-loc-258 city-loc-48) 16)
  ; 560,1473 -> 416,1425
  (road city-loc-48 city-loc-258)
  (= (road-length city-loc-48 city-loc-258) 16)
  ; 416,1425 -> 486,1562
  (road city-loc-258 city-loc-99)
  (= (road-length city-loc-258 city-loc-99) 16)
  ; 486,1562 -> 416,1425
  (road city-loc-99 city-loc-258)
  (= (road-length city-loc-99 city-loc-258) 16)
  ; 416,1425 -> 324,1316
  (road city-loc-258 city-loc-133)
  (= (road-length city-loc-258 city-loc-133) 15)
  ; 324,1316 -> 416,1425
  (road city-loc-133 city-loc-258)
  (= (road-length city-loc-133 city-loc-258) 15)
  ; 416,1425 -> 323,1468
  (road city-loc-258 city-loc-205)
  (= (road-length city-loc-258 city-loc-205) 11)
  ; 323,1468 -> 416,1425
  (road city-loc-205 city-loc-258)
  (= (road-length city-loc-205 city-loc-258) 11)
  ; 805,713 -> 910,734
  (road city-loc-259 city-loc-101)
  (= (road-length city-loc-259 city-loc-101) 11)
  ; 910,734 -> 805,713
  (road city-loc-101 city-loc-259)
  (= (road-length city-loc-101 city-loc-259) 11)
  ; 805,713 -> 677,641
  (road city-loc-259 city-loc-144)
  (= (road-length city-loc-259 city-loc-144) 15)
  ; 677,641 -> 805,713
  (road city-loc-144 city-loc-259)
  (= (road-length city-loc-144 city-loc-259) 15)
  ; 805,713 -> 825,853
  (road city-loc-259 city-loc-187)
  (= (road-length city-loc-259 city-loc-187) 15)
  ; 825,853 -> 805,713
  (road city-loc-187 city-loc-259)
  (= (road-length city-loc-187 city-loc-259) 15)
  ; 805,713 -> 861,622
  (road city-loc-259 city-loc-193)
  (= (road-length city-loc-259 city-loc-193) 11)
  ; 861,622 -> 805,713
  (road city-loc-193 city-loc-259)
  (= (road-length city-loc-193 city-loc-259) 11)
  ; 664,397 -> 508,395
  (road city-loc-260 city-loc-98)
  (= (road-length city-loc-260 city-loc-98) 16)
  ; 508,395 -> 664,397
  (road city-loc-98 city-loc-260)
  (= (road-length city-loc-98 city-loc-260) 16)
  ; 664,397 -> 698,261
  (road city-loc-260 city-loc-100)
  (= (road-length city-loc-260 city-loc-100) 14)
  ; 698,261 -> 664,397
  (road city-loc-100 city-loc-260)
  (= (road-length city-loc-100 city-loc-260) 14)
  ; 664,397 -> 787,470
  (road city-loc-260 city-loc-172)
  (= (road-length city-loc-260 city-loc-172) 15)
  ; 787,470 -> 664,397
  (road city-loc-172 city-loc-260)
  (= (road-length city-loc-172 city-loc-260) 15)
  ; 1207,2071 -> 1183,1952
  (road city-loc-261 city-loc-22)
  (= (road-length city-loc-261 city-loc-22) 13)
  ; 1183,1952 -> 1207,2071
  (road city-loc-22 city-loc-261)
  (= (road-length city-loc-22 city-loc-261) 13)
  ; 1207,2071 -> 1090,2020
  (road city-loc-261 city-loc-45)
  (= (road-length city-loc-261 city-loc-45) 13)
  ; 1090,2020 -> 1207,2071
  (road city-loc-45 city-loc-261)
  (= (road-length city-loc-45 city-loc-261) 13)
  ; 1207,2071 -> 1240,2168
  (road city-loc-261 city-loc-110)
  (= (road-length city-loc-261 city-loc-110) 11)
  ; 1240,2168 -> 1207,2071
  (road city-loc-110 city-loc-261)
  (= (road-length city-loc-110 city-loc-261) 11)
  ; 623,491 -> 508,395
  (road city-loc-262 city-loc-98)
  (= (road-length city-loc-262 city-loc-98) 15)
  ; 508,395 -> 623,491
  (road city-loc-98 city-loc-262)
  (= (road-length city-loc-98 city-loc-262) 15)
  ; 623,491 -> 564,608
  (road city-loc-262 city-loc-113)
  (= (road-length city-loc-262 city-loc-113) 14)
  ; 564,608 -> 623,491
  (road city-loc-113 city-loc-262)
  (= (road-length city-loc-113 city-loc-262) 14)
  ; 623,491 -> 664,397
  (road city-loc-262 city-loc-260)
  (= (road-length city-loc-262 city-loc-260) 11)
  ; 664,397 -> 623,491
  (road city-loc-260 city-loc-262)
  (= (road-length city-loc-260 city-loc-262) 11)
  ; 1274,1901 -> 1183,1952
  (road city-loc-263 city-loc-22)
  (= (road-length city-loc-263 city-loc-22) 11)
  ; 1183,1952 -> 1274,1901
  (road city-loc-22 city-loc-263)
  (= (road-length city-loc-22 city-loc-263) 11)
  ; 1274,1901 -> 1307,1755
  (road city-loc-263 city-loc-123)
  (= (road-length city-loc-263 city-loc-123) 15)
  ; 1307,1755 -> 1274,1901
  (road city-loc-123 city-loc-263)
  (= (road-length city-loc-123 city-loc-263) 15)
  ; 1274,1901 -> 1365,2023
  (road city-loc-263 city-loc-129)
  (= (road-length city-loc-263 city-loc-129) 16)
  ; 1365,2023 -> 1274,1901
  (road city-loc-129 city-loc-263)
  (= (road-length city-loc-129 city-loc-263) 16)
  ; 1274,1901 -> 1193,1833
  (road city-loc-263 city-loc-213)
  (= (road-length city-loc-263 city-loc-213) 11)
  ; 1193,1833 -> 1274,1901
  (road city-loc-213 city-loc-263)
  (= (road-length city-loc-213 city-loc-263) 11)
  ; 1274,1901 -> 1424,1923
  (road city-loc-263 city-loc-217)
  (= (road-length city-loc-263 city-loc-217) 16)
  ; 1424,1923 -> 1274,1901
  (road city-loc-217 city-loc-263)
  (= (road-length city-loc-217 city-loc-263) 16)
  ; 227,1279 -> 324,1316
  (road city-loc-264 city-loc-133)
  (= (road-length city-loc-264 city-loc-133) 11)
  ; 324,1316 -> 227,1279
  (road city-loc-133 city-loc-264)
  (= (road-length city-loc-133 city-loc-264) 11)
  ; 227,1279 -> 169,1391
  (road city-loc-264 city-loc-140)
  (= (road-length city-loc-264 city-loc-140) 13)
  ; 169,1391 -> 227,1279
  (road city-loc-140 city-loc-264)
  (= (road-length city-loc-140 city-loc-264) 13)
  ; 227,1279 -> 142,1203
  (road city-loc-264 city-loc-189)
  (= (road-length city-loc-264 city-loc-189) 12)
  ; 142,1203 -> 227,1279
  (road city-loc-189 city-loc-264)
  (= (road-length city-loc-189 city-loc-264) 12)
  ; 333,1046 -> 222,1121
  (road city-loc-265 city-loc-46)
  (= (road-length city-loc-265 city-loc-46) 14)
  ; 222,1121 -> 333,1046
  (road city-loc-46 city-loc-265)
  (= (road-length city-loc-46 city-loc-265) 14)
  ; 333,1046 -> 339,1154
  (road city-loc-265 city-loc-108)
  (= (road-length city-loc-265 city-loc-108) 11)
  ; 339,1154 -> 333,1046
  (road city-loc-108 city-loc-265)
  (= (road-length city-loc-108 city-loc-265) 11)
  ; 333,1046 -> 462,1009
  (road city-loc-265 city-loc-197)
  (= (road-length city-loc-265 city-loc-197) 14)
  ; 462,1009 -> 333,1046
  (road city-loc-197 city-loc-265)
  (= (road-length city-loc-197 city-loc-265) 14)
  ; 287,882 -> 388,847
  (road city-loc-266 city-loc-41)
  (= (road-length city-loc-266 city-loc-41) 11)
  ; 388,847 -> 287,882
  (road city-loc-41 city-loc-266)
  (= (road-length city-loc-41 city-loc-266) 11)
  ; 287,882 -> 193,965
  (road city-loc-266 city-loc-53)
  (= (road-length city-loc-266 city-loc-53) 13)
  ; 193,965 -> 287,882
  (road city-loc-53 city-loc-266)
  (= (road-length city-loc-53 city-loc-266) 13)
  ; 287,882 -> 311,775
  (road city-loc-266 city-loc-232)
  (= (road-length city-loc-266 city-loc-232) 11)
  ; 311,775 -> 287,882
  (road city-loc-232 city-loc-266)
  (= (road-length city-loc-232 city-loc-266) 11)
  ; 287,882 -> 196,828
  (road city-loc-266 city-loc-239)
  (= (road-length city-loc-266 city-loc-239) 11)
  ; 196,828 -> 287,882
  (road city-loc-239 city-loc-266)
  (= (road-length city-loc-239 city-loc-266) 11)
  ; 188,2119 -> 215,2002
  (road city-loc-267 city-loc-39)
  (= (road-length city-loc-267 city-loc-39) 12)
  ; 215,2002 -> 188,2119
  (road city-loc-39 city-loc-267)
  (= (road-length city-loc-39 city-loc-267) 12)
  ; 188,2119 -> 86,2126
  (road city-loc-267 city-loc-82)
  (= (road-length city-loc-267 city-loc-82) 11)
  ; 86,2126 -> 188,2119
  (road city-loc-82 city-loc-267)
  (= (road-length city-loc-82 city-loc-267) 11)
  ; 188,2119 -> 205,2220
  (road city-loc-267 city-loc-249)
  (= (road-length city-loc-267 city-loc-249) 11)
  ; 205,2220 -> 188,2119
  (road city-loc-249 city-loc-267)
  (= (road-length city-loc-249 city-loc-267) 11)
  ; 665,1696 -> 642,1798
  (road city-loc-268 city-loc-66)
  (= (road-length city-loc-268 city-loc-66) 11)
  ; 642,1798 -> 665,1696
  (road city-loc-66 city-loc-268)
  (= (road-length city-loc-66 city-loc-268) 11)
  ; 665,1696 -> 702,1593
  (road city-loc-268 city-loc-76)
  (= (road-length city-loc-268 city-loc-76) 11)
  ; 702,1593 -> 665,1696
  (road city-loc-76 city-loc-268)
  (= (road-length city-loc-76 city-loc-268) 11)
  ; 665,1696 -> 819,1685
  (road city-loc-268 city-loc-226)
  (= (road-length city-loc-268 city-loc-226) 16)
  ; 819,1685 -> 665,1696
  (road city-loc-226 city-loc-268)
  (= (road-length city-loc-226 city-loc-268) 16)
  ; 665,1696 -> 754,1798
  (road city-loc-268 city-loc-234)
  (= (road-length city-loc-268 city-loc-234) 14)
  ; 754,1798 -> 665,1696
  (road city-loc-234 city-loc-268)
  (= (road-length city-loc-234 city-loc-268) 14)
  ; 267,1865 -> 215,2002
  (road city-loc-269 city-loc-39)
  (= (road-length city-loc-269 city-loc-39) 15)
  ; 215,2002 -> 267,1865
  (road city-loc-39 city-loc-269)
  (= (road-length city-loc-39 city-loc-269) 15)
  ; 267,1865 -> 225,1771
  (road city-loc-269 city-loc-130)
  (= (road-length city-loc-269 city-loc-130) 11)
  ; 225,1771 -> 267,1865
  (road city-loc-130 city-loc-269)
  (= (road-length city-loc-130 city-loc-269) 11)
  ; 267,1865 -> 360,1925
  (road city-loc-269 city-loc-170)
  (= (road-length city-loc-269 city-loc-170) 12)
  ; 360,1925 -> 267,1865
  (road city-loc-170 city-loc-269)
  (= (road-length city-loc-170 city-loc-269) 12)
  ; 267,1865 -> 387,1776
  (road city-loc-269 city-loc-176)
  (= (road-length city-loc-269 city-loc-176) 15)
  ; 387,1776 -> 267,1865
  (road city-loc-176 city-loc-269)
  (= (road-length city-loc-176 city-loc-269) 15)
  ; 267,1865 -> 161,1886
  (road city-loc-269 city-loc-184)
  (= (road-length city-loc-269 city-loc-184) 11)
  ; 161,1886 -> 267,1865
  (road city-loc-184 city-loc-269)
  (= (road-length city-loc-184 city-loc-269) 11)
  ; 1698,576 -> 1711,683
  (road city-loc-270 city-loc-7)
  (= (road-length city-loc-270 city-loc-7) 11)
  ; 1711,683 -> 1698,576
  (road city-loc-7 city-loc-270)
  (= (road-length city-loc-7 city-loc-270) 11)
  ; 1698,576 -> 1715,448
  (road city-loc-270 city-loc-30)
  (= (road-length city-loc-270 city-loc-30) 13)
  ; 1715,448 -> 1698,576
  (road city-loc-30 city-loc-270)
  (= (road-length city-loc-30 city-loc-270) 13)
  ; 1698,576 -> 1594,645
  (road city-loc-270 city-loc-83)
  (= (road-length city-loc-270 city-loc-83) 13)
  ; 1594,645 -> 1698,576
  (road city-loc-83 city-loc-270)
  (= (road-length city-loc-83 city-loc-270) 13)
  ; 1698,576 -> 1603,482
  (road city-loc-270 city-loc-208)
  (= (road-length city-loc-270 city-loc-208) 14)
  ; 1603,482 -> 1698,576
  (road city-loc-208 city-loc-270)
  (= (road-length city-loc-208 city-loc-270) 14)
  ; 1698,576 -> 1802,625
  (road city-loc-270 city-loc-256)
  (= (road-length city-loc-270 city-loc-256) 12)
  ; 1802,625 -> 1698,576
  (road city-loc-256 city-loc-270)
  (= (road-length city-loc-256 city-loc-270) 12)
  ; 1353,1468 -> 1455,1438
  (road city-loc-271 city-loc-8)
  (= (road-length city-loc-271 city-loc-8) 11)
  ; 1455,1438 -> 1353,1468
  (road city-loc-8 city-loc-271)
  (= (road-length city-loc-8 city-loc-271) 11)
  ; 1353,1468 -> 1281,1589
  (road city-loc-271 city-loc-27)
  (= (road-length city-loc-271 city-loc-27) 15)
  ; 1281,1589 -> 1353,1468
  (road city-loc-27 city-loc-271)
  (= (road-length city-loc-27 city-loc-271) 15)
  ; 1353,1468 -> 1382,1598
  (road city-loc-271 city-loc-62)
  (= (road-length city-loc-271 city-loc-62) 14)
  ; 1382,1598 -> 1353,1468
  (road city-loc-62 city-loc-271)
  (= (road-length city-loc-62 city-loc-271) 14)
  ; 1353,1468 -> 1243,1407
  (road city-loc-271 city-loc-95)
  (= (road-length city-loc-271 city-loc-95) 13)
  ; 1243,1407 -> 1353,1468
  (road city-loc-95 city-loc-271)
  (= (road-length city-loc-95 city-loc-271) 13)
  ; 1353,1468 -> 1373,1353
  (road city-loc-271 city-loc-247)
  (= (road-length city-loc-271 city-loc-247) 12)
  ; 1373,1353 -> 1353,1468
  (road city-loc-247 city-loc-271)
  (= (road-length city-loc-247 city-loc-271) 12)
  ; 819,2108 -> 682,2123
  (road city-loc-272 city-loc-97)
  (= (road-length city-loc-272 city-loc-97) 14)
  ; 682,2123 -> 819,2108
  (road city-loc-97 city-loc-272)
  (= (road-length city-loc-97 city-loc-272) 14)
  ; 819,2108 -> 793,1995
  (road city-loc-272 city-loc-104)
  (= (road-length city-loc-272 city-loc-104) 12)
  ; 793,1995 -> 819,2108
  (road city-loc-104 city-loc-272)
  (= (road-length city-loc-104 city-loc-272) 12)
  ; 819,2108 -> 892,2018
  (road city-loc-272 city-loc-158)
  (= (road-length city-loc-272 city-loc-158) 12)
  ; 892,2018 -> 819,2108
  (road city-loc-158 city-loc-272)
  (= (road-length city-loc-158 city-loc-272) 12)
  ; 819,2108 -> 919,2121
  (road city-loc-272 city-loc-195)
  (= (road-length city-loc-272 city-loc-195) 11)
  ; 919,2121 -> 819,2108
  (road city-loc-195 city-loc-272)
  (= (road-length city-loc-195 city-loc-272) 11)
  ; 819,2108 -> 831,2218
  (road city-loc-272 city-loc-215)
  (= (road-length city-loc-272 city-loc-215) 12)
  ; 831,2218 -> 819,2108
  (road city-loc-215 city-loc-272)
  (= (road-length city-loc-215 city-loc-272) 12)
  ; 580,1599 -> 560,1473
  (road city-loc-273 city-loc-48)
  (= (road-length city-loc-273 city-loc-48) 13)
  ; 560,1473 -> 580,1599
  (road city-loc-48 city-loc-273)
  (= (road-length city-loc-48 city-loc-273) 13)
  ; 580,1599 -> 470,1689
  (road city-loc-273 city-loc-54)
  (= (road-length city-loc-273 city-loc-54) 15)
  ; 470,1689 -> 580,1599
  (road city-loc-54 city-loc-273)
  (= (road-length city-loc-54 city-loc-273) 15)
  ; 580,1599 -> 702,1593
  (road city-loc-273 city-loc-76)
  (= (road-length city-loc-273 city-loc-76) 13)
  ; 702,1593 -> 580,1599
  (road city-loc-76 city-loc-273)
  (= (road-length city-loc-76 city-loc-273) 13)
  ; 580,1599 -> 486,1562
  (road city-loc-273 city-loc-99)
  (= (road-length city-loc-273 city-loc-99) 11)
  ; 486,1562 -> 580,1599
  (road city-loc-99 city-loc-273)
  (= (road-length city-loc-99 city-loc-273) 11)
  ; 580,1599 -> 665,1696
  (road city-loc-273 city-loc-268)
  (= (road-length city-loc-273 city-loc-268) 13)
  ; 665,1696 -> 580,1599
  (road city-loc-268 city-loc-273)
  (= (road-length city-loc-268 city-loc-273) 13)
  ; 1745,1262 -> 1640,1342
  (road city-loc-274 city-loc-71)
  (= (road-length city-loc-274 city-loc-71) 14)
  ; 1640,1342 -> 1745,1262
  (road city-loc-71 city-loc-274)
  (= (road-length city-loc-71 city-loc-274) 14)
  ; 1745,1262 -> 1864,1255
  (road city-loc-274 city-loc-156)
  (= (road-length city-loc-274 city-loc-156) 12)
  ; 1864,1255 -> 1745,1262
  (road city-loc-156 city-loc-274)
  (= (road-length city-loc-156 city-loc-274) 12)
  ; 1745,1262 -> 1662,1187
  (road city-loc-274 city-loc-163)
  (= (road-length city-loc-274 city-loc-163) 12)
  ; 1662,1187 -> 1745,1262
  (road city-loc-163 city-loc-274)
  (= (road-length city-loc-163 city-loc-274) 12)
  ; 1745,1262 -> 1727,1109
  (road city-loc-274 city-loc-177)
  (= (road-length city-loc-274 city-loc-177) 16)
  ; 1727,1109 -> 1745,1262
  (road city-loc-177 city-loc-274)
  (= (road-length city-loc-177 city-loc-274) 16)
  ; 1745,1262 -> 1750,1369
  (road city-loc-274 city-loc-223)
  (= (road-length city-loc-274 city-loc-223) 11)
  ; 1750,1369 -> 1745,1262
  (road city-loc-223 city-loc-274)
  (= (road-length city-loc-223 city-loc-274) 11)
  ; 364,949 -> 388,847
  (road city-loc-275 city-loc-41)
  (= (road-length city-loc-275 city-loc-41) 11)
  ; 388,847 -> 364,949
  (road city-loc-41 city-loc-275)
  (= (road-length city-loc-41 city-loc-275) 11)
  ; 364,949 -> 462,1009
  (road city-loc-275 city-loc-197)
  (= (road-length city-loc-275 city-loc-197) 12)
  ; 462,1009 -> 364,949
  (road city-loc-197 city-loc-275)
  (= (road-length city-loc-197 city-loc-275) 12)
  ; 364,949 -> 333,1046
  (road city-loc-275 city-loc-265)
  (= (road-length city-loc-275 city-loc-265) 11)
  ; 333,1046 -> 364,949
  (road city-loc-265 city-loc-275)
  (= (road-length city-loc-265 city-loc-275) 11)
  ; 364,949 -> 287,882
  (road city-loc-275 city-loc-266)
  (= (road-length city-loc-275 city-loc-266) 11)
  ; 287,882 -> 364,949
  (road city-loc-266 city-loc-275)
  (= (road-length city-loc-266 city-loc-275) 11)
  ; 1399,17 -> 1299,117
  (road city-loc-276 city-loc-85)
  (= (road-length city-loc-276 city-loc-85) 15)
  ; 1299,117 -> 1399,17
  (road city-loc-85 city-loc-276)
  (= (road-length city-loc-85 city-loc-276) 15)
  ; 1399,17 -> 1443,114
  (road city-loc-276 city-loc-94)
  (= (road-length city-loc-276 city-loc-94) 11)
  ; 1443,114 -> 1399,17
  (road city-loc-94 city-loc-276)
  (= (road-length city-loc-94 city-loc-276) 11)
  ; 1399,17 -> 1244,23
  (road city-loc-276 city-loc-183)
  (= (road-length city-loc-276 city-loc-183) 16)
  ; 1244,23 -> 1399,17
  (road city-loc-183 city-loc-276)
  (= (road-length city-loc-183 city-loc-276) 16)
  ; 2136,502 -> 2084,406
  (road city-loc-277 city-loc-120)
  (= (road-length city-loc-277 city-loc-120) 11)
  ; 2084,406 -> 2136,502
  (road city-loc-120 city-loc-277)
  (= (road-length city-loc-120 city-loc-277) 11)
  ; 2136,502 -> 2203,618
  (road city-loc-277 city-loc-121)
  (= (road-length city-loc-277 city-loc-121) 14)
  ; 2203,618 -> 2136,502
  (road city-loc-121 city-loc-277)
  (= (road-length city-loc-121 city-loc-277) 14)
  ; 2136,502 -> 2215,440
  (road city-loc-277 city-loc-166)
  (= (road-length city-loc-277 city-loc-166) 10)
  ; 2215,440 -> 2136,502
  (road city-loc-166 city-loc-277)
  (= (road-length city-loc-166 city-loc-277) 10)
  ; 2136,502 -> 2029,517
  (road city-loc-277 city-loc-235)
  (= (road-length city-loc-277 city-loc-235) 11)
  ; 2029,517 -> 2136,502
  (road city-loc-235 city-loc-277)
  (= (road-length city-loc-235 city-loc-277) 11)
  ; 12,1464 -> 50,1565
  (road city-loc-278 city-loc-102)
  (= (road-length city-loc-278 city-loc-102) 11)
  ; 50,1565 -> 12,1464
  (road city-loc-102 city-loc-278)
  (= (road-length city-loc-102 city-loc-278) 11)
  ; 12,1464 -> 127,1486
  (road city-loc-278 city-loc-175)
  (= (road-length city-loc-278 city-loc-175) 12)
  ; 127,1486 -> 12,1464
  (road city-loc-175 city-loc-278)
  (= (road-length city-loc-175 city-loc-278) 12)
  ; 12,1464 -> 28,1363
  (road city-loc-278 city-loc-236)
  (= (road-length city-loc-278 city-loc-236) 11)
  ; 28,1363 -> 12,1464
  (road city-loc-236 city-loc-278)
  (= (road-length city-loc-236 city-loc-278) 11)
  ; 1321,1111 -> 1349,1236
  (road city-loc-279 city-loc-10)
  (= (road-length city-loc-279 city-loc-10) 13)
  ; 1349,1236 -> 1321,1111
  (road city-loc-10 city-loc-279)
  (= (road-length city-loc-10 city-loc-279) 13)
  ; 1321,1111 -> 1190,1131
  (road city-loc-279 city-loc-32)
  (= (road-length city-loc-279 city-loc-32) 14)
  ; 1190,1131 -> 1321,1111
  (road city-loc-32 city-loc-279)
  (= (road-length city-loc-32 city-loc-279) 14)
  ; 1321,1111 -> 1293,1010
  (road city-loc-279 city-loc-34)
  (= (road-length city-loc-279 city-loc-34) 11)
  ; 1293,1010 -> 1321,1111
  (road city-loc-34 city-loc-279)
  (= (road-length city-loc-34 city-loc-279) 11)
  ; 1321,1111 -> 1408,1006
  (road city-loc-279 city-loc-191)
  (= (road-length city-loc-279 city-loc-191) 14)
  ; 1408,1006 -> 1321,1111
  (road city-loc-191 city-loc-279)
  (= (road-length city-loc-191 city-loc-279) 14)
  ; 1321,1111 -> 1436,1131
  (road city-loc-279 city-loc-221)
  (= (road-length city-loc-279 city-loc-221) 12)
  ; 1436,1131 -> 1321,1111
  (road city-loc-221 city-loc-279)
  (= (road-length city-loc-221 city-loc-279) 12)
  ; 1353,2171 -> 1468,2096
  (road city-loc-280 city-loc-77)
  (= (road-length city-loc-280 city-loc-77) 14)
  ; 1468,2096 -> 1353,2171
  (road city-loc-77 city-loc-280)
  (= (road-length city-loc-77 city-loc-280) 14)
  ; 1353,2171 -> 1240,2168
  (road city-loc-280 city-loc-110)
  (= (road-length city-loc-280 city-loc-110) 12)
  ; 1240,2168 -> 1353,2171
  (road city-loc-110 city-loc-280)
  (= (road-length city-loc-110 city-loc-280) 12)
  ; 1353,2171 -> 1365,2023
  (road city-loc-280 city-loc-129)
  (= (road-length city-loc-280 city-loc-129) 15)
  ; 1365,2023 -> 1353,2171
  (road city-loc-129 city-loc-280)
  (= (road-length city-loc-129 city-loc-280) 15)
  ; 1353,2171 -> 1427,2245
  (road city-loc-280 city-loc-200)
  (= (road-length city-loc-280 city-loc-200) 11)
  ; 1427,2245 -> 1353,2171
  (road city-loc-200 city-loc-280)
  (= (road-length city-loc-200 city-loc-280) 11)
  ; 1917,1340 -> 2067,1344
  (road city-loc-281 city-loc-65)
  (= (road-length city-loc-281 city-loc-65) 15)
  ; 2067,1344 -> 1917,1340
  (road city-loc-65 city-loc-281)
  (= (road-length city-loc-65 city-loc-281) 15)
  ; 1917,1340 -> 1864,1255
  (road city-loc-281 city-loc-156)
  (= (road-length city-loc-281 city-loc-156) 10)
  ; 1864,1255 -> 1917,1340
  (road city-loc-156 city-loc-281)
  (= (road-length city-loc-156 city-loc-281) 10)
  ; 1917,1340 -> 1913,1450
  (road city-loc-281 city-loc-171)
  (= (road-length city-loc-281 city-loc-171) 11)
  ; 1913,1450 -> 1917,1340
  (road city-loc-171 city-loc-281)
  (= (road-length city-loc-171 city-loc-281) 11)
  ; 98,1994 -> 215,2002
  (road city-loc-282 city-loc-39)
  (= (road-length city-loc-282 city-loc-39) 12)
  ; 215,2002 -> 98,1994
  (road city-loc-39 city-loc-282)
  (= (road-length city-loc-39 city-loc-282) 12)
  ; 98,1994 -> 14,2054
  (road city-loc-282 city-loc-57)
  (= (road-length city-loc-282 city-loc-57) 11)
  ; 14,2054 -> 98,1994
  (road city-loc-57 city-loc-282)
  (= (road-length city-loc-57 city-loc-282) 11)
  ; 98,1994 -> 86,2126
  (road city-loc-282 city-loc-82)
  (= (road-length city-loc-282 city-loc-82) 14)
  ; 86,2126 -> 98,1994
  (road city-loc-82 city-loc-282)
  (= (road-length city-loc-82 city-loc-282) 14)
  ; 98,1994 -> 55,1887
  (road city-loc-282 city-loc-89)
  (= (road-length city-loc-282 city-loc-89) 12)
  ; 55,1887 -> 98,1994
  (road city-loc-89 city-loc-282)
  (= (road-length city-loc-89 city-loc-282) 12)
  ; 98,1994 -> 161,1886
  (road city-loc-282 city-loc-184)
  (= (road-length city-loc-282 city-loc-184) 13)
  ; 161,1886 -> 98,1994
  (road city-loc-184 city-loc-282)
  (= (road-length city-loc-184 city-loc-282) 13)
  ; 98,1994 -> 188,2119
  (road city-loc-282 city-loc-267)
  (= (road-length city-loc-282 city-loc-267) 16)
  ; 188,2119 -> 98,1994
  (road city-loc-267 city-loc-282)
  (= (road-length city-loc-267 city-loc-282) 16)
  ; 1486,637 -> 1382,579
  (road city-loc-283 city-loc-1)
  (= (road-length city-loc-283 city-loc-1) 12)
  ; 1382,579 -> 1486,637
  (road city-loc-1 city-loc-283)
  (= (road-length city-loc-1 city-loc-283) 12)
  ; 1486,637 -> 1594,645
  (road city-loc-283 city-loc-83)
  (= (road-length city-loc-283 city-loc-83) 11)
  ; 1594,645 -> 1486,637
  (road city-loc-83 city-loc-283)
  (= (road-length city-loc-83 city-loc-283) 11)
  ; 1486,637 -> 1402,705
  (road city-loc-283 city-loc-150)
  (= (road-length city-loc-283 city-loc-150) 11)
  ; 1402,705 -> 1486,637
  (road city-loc-150 city-loc-283)
  (= (road-length city-loc-150 city-loc-283) 11)
  ; 1486,637 -> 1476,513
  (road city-loc-283 city-loc-237)
  (= (road-length city-loc-283 city-loc-237) 13)
  ; 1476,513 -> 1486,637
  (road city-loc-237 city-loc-283)
  (= (road-length city-loc-237 city-loc-283) 13)
  ; 1533,1165 -> 1494,1293
  (road city-loc-284 city-loc-126)
  (= (road-length city-loc-284 city-loc-126) 14)
  ; 1494,1293 -> 1533,1165
  (road city-loc-126 city-loc-284)
  (= (road-length city-loc-126 city-loc-284) 14)
  ; 1533,1165 -> 1662,1187
  (road city-loc-284 city-loc-163)
  (= (road-length city-loc-284 city-loc-163) 14)
  ; 1662,1187 -> 1533,1165
  (road city-loc-163 city-loc-284)
  (= (road-length city-loc-163 city-loc-284) 14)
  ; 1533,1165 -> 1570,1060
  (road city-loc-284 city-loc-173)
  (= (road-length city-loc-284 city-loc-173) 12)
  ; 1570,1060 -> 1533,1165
  (road city-loc-173 city-loc-284)
  (= (road-length city-loc-173 city-loc-284) 12)
  ; 1533,1165 -> 1436,1131
  (road city-loc-284 city-loc-221)
  (= (road-length city-loc-284 city-loc-221) 11)
  ; 1436,1131 -> 1533,1165
  (road city-loc-221 city-loc-284)
  (= (road-length city-loc-221 city-loc-284) 11)
  ; 1064,199 -> 1169,208
  (road city-loc-285 city-loc-51)
  (= (road-length city-loc-285 city-loc-51) 11)
  ; 1169,208 -> 1064,199
  (road city-loc-51 city-loc-285)
  (= (road-length city-loc-51 city-loc-285) 11)
  ; 1064,199 -> 1055,306
  (road city-loc-285 city-loc-142)
  (= (road-length city-loc-285 city-loc-142) 11)
  ; 1055,306 -> 1064,199
  (road city-loc-142 city-loc-285)
  (= (road-length city-loc-142 city-loc-285) 11)
  ; 1064,199 -> 974,145
  (road city-loc-285 city-loc-222)
  (= (road-length city-loc-285 city-loc-222) 11)
  ; 974,145 -> 1064,199
  (road city-loc-222 city-loc-285)
  (= (road-length city-loc-222 city-loc-285) 11)
  ; 529,1084 -> 641,1108
  (road city-loc-286 city-loc-50)
  (= (road-length city-loc-286 city-loc-50) 12)
  ; 641,1108 -> 529,1084
  (road city-loc-50 city-loc-286)
  (= (road-length city-loc-50 city-loc-286) 12)
  ; 529,1084 -> 462,1009
  (road city-loc-286 city-loc-197)
  (= (road-length city-loc-286 city-loc-197) 11)
  ; 462,1009 -> 529,1084
  (road city-loc-197 city-loc-286)
  (= (road-length city-loc-197 city-loc-286) 11)
  ; 529,1084 -> 496,1183
  (road city-loc-286 city-loc-229)
  (= (road-length city-loc-286 city-loc-229) 11)
  ; 496,1183 -> 529,1084
  (road city-loc-229 city-loc-286)
  (= (road-length city-loc-229 city-loc-286) 11)
  ; 10,759 -> 91,859
  (road city-loc-287 city-loc-80)
  (= (road-length city-loc-287 city-loc-80) 13)
  ; 91,859 -> 10,759
  (road city-loc-80 city-loc-287)
  (= (road-length city-loc-80 city-loc-287) 13)
  ; 10,759 -> 12,633
  (road city-loc-287 city-loc-151)
  (= (road-length city-loc-287 city-loc-151) 13)
  ; 12,633 -> 10,759
  (road city-loc-151 city-loc-287)
  (= (road-length city-loc-151 city-loc-287) 13)
  ; 10,759 -> 149,730
  (road city-loc-287 city-loc-231)
  (= (road-length city-loc-287 city-loc-231) 15)
  ; 149,730 -> 10,759
  (road city-loc-231 city-loc-287)
  (= (road-length city-loc-231 city-loc-287) 15)
  ; 199,18 -> 76,28
  (road city-loc-288 city-loc-52)
  (= (road-length city-loc-288 city-loc-52) 13)
  ; 76,28 -> 199,18
  (road city-loc-52 city-loc-288)
  (= (road-length city-loc-52 city-loc-288) 13)
  ; 199,18 -> 243,119
  (road city-loc-288 city-loc-227)
  (= (road-length city-loc-288 city-loc-227) 11)
  ; 243,119 -> 199,18
  (road city-loc-227 city-loc-288)
  (= (road-length city-loc-227 city-loc-288) 11)
  ; 2209,2032 -> 2067,2023
  (road city-loc-289 city-loc-47)
  (= (road-length city-loc-289 city-loc-47) 15)
  ; 2067,2023 -> 2209,2032
  (road city-loc-47 city-loc-289)
  (= (road-length city-loc-47 city-loc-289) 15)
  ; 2209,2032 -> 2188,1902
  (road city-loc-289 city-loc-109)
  (= (road-length city-loc-289 city-loc-109) 14)
  ; 2188,1902 -> 2209,2032
  (road city-loc-109 city-loc-289)
  (= (road-length city-loc-109 city-loc-289) 14)
  ; 2209,2032 -> 2177,2137
  (road city-loc-289 city-loc-242)
  (= (road-length city-loc-289 city-loc-242) 11)
  ; 2177,2137 -> 2209,2032
  (road city-loc-242 city-loc-289)
  (= (road-length city-loc-242 city-loc-289) 11)
  ; 1071,1130 -> 1190,1131
  (road city-loc-290 city-loc-32)
  (= (road-length city-loc-290 city-loc-32) 12)
  ; 1190,1131 -> 1071,1130
  (road city-loc-32 city-loc-290)
  (= (road-length city-loc-32 city-loc-290) 12)
  ; 1071,1130 -> 1032,996
  (road city-loc-290 city-loc-146)
  (= (road-length city-loc-290 city-loc-146) 14)
  ; 1032,996 -> 1071,1130
  (road city-loc-146 city-loc-290)
  (= (road-length city-loc-146 city-loc-290) 14)
  ; 1071,1130 -> 966,1169
  (road city-loc-290 city-loc-224)
  (= (road-length city-loc-290 city-loc-224) 12)
  ; 966,1169 -> 1071,1130
  (road city-loc-224 city-loc-290)
  (= (road-length city-loc-224 city-loc-290) 12)
  ; 1071,1130 -> 1113,1251
  (road city-loc-290 city-loc-253)
  (= (road-length city-loc-290 city-loc-253) 13)
  ; 1113,1251 -> 1071,1130
  (road city-loc-253 city-loc-290)
  (= (road-length city-loc-253 city-loc-290) 13)
  ; 1252,475 -> 1352,472
  (road city-loc-291 city-loc-107)
  (= (road-length city-loc-291 city-loc-107) 10)
  ; 1352,472 -> 1252,475
  (road city-loc-107 city-loc-291)
  (= (road-length city-loc-107 city-loc-291) 10)
  ; 1252,475 -> 1181,400
  (road city-loc-291 city-loc-132)
  (= (road-length city-loc-291 city-loc-132) 11)
  ; 1181,400 -> 1252,475
  (road city-loc-132 city-loc-291)
  (= (road-length city-loc-132 city-loc-291) 11)
  ; 1252,475 -> 1203,579
  (road city-loc-291 city-loc-141)
  (= (road-length city-loc-291 city-loc-141) 12)
  ; 1203,579 -> 1252,475
  (road city-loc-141 city-loc-291)
  (= (road-length city-loc-141 city-loc-291) 12)
  ; 1252,475 -> 1123,504
  (road city-loc-291 city-loc-214)
  (= (road-length city-loc-291 city-loc-214) 14)
  ; 1123,504 -> 1252,475
  (road city-loc-214 city-loc-291)
  (= (road-length city-loc-214 city-loc-291) 14)
  ; 2067,1681 -> 2188,1640
  (road city-loc-292 city-loc-9)
  (= (road-length city-loc-292 city-loc-9) 13)
  ; 2188,1640 -> 2067,1681
  (road city-loc-9 city-loc-292)
  (= (road-length city-loc-9 city-loc-292) 13)
  ; 2067,1681 -> 2085,1810
  (road city-loc-292 city-loc-36)
  (= (road-length city-loc-292 city-loc-36) 13)
  ; 2085,1810 -> 2067,1681
  (road city-loc-36 city-loc-292)
  (= (road-length city-loc-36 city-loc-292) 13)
  ; 2067,1681 -> 2002,1577
  (road city-loc-292 city-loc-220)
  (= (road-length city-loc-292 city-loc-220) 13)
  ; 2002,1577 -> 2067,1681
  (road city-loc-220 city-loc-292)
  (= (road-length city-loc-220 city-loc-292) 13)
  ; 2067,1681 -> 2103,1556
  (road city-loc-292 city-loc-240)
  (= (road-length city-loc-292 city-loc-240) 13)
  ; 2103,1556 -> 2067,1681
  (road city-loc-240 city-loc-292)
  (= (road-length city-loc-240 city-loc-292) 13)
  ; 113,341 -> 215,325
  (road city-loc-293 city-loc-37)
  (= (road-length city-loc-293 city-loc-37) 11)
  ; 215,325 -> 113,341
  (road city-loc-37 city-loc-293)
  (= (road-length city-loc-37 city-loc-293) 11)
  ; 113,341 -> 125,453
  (road city-loc-293 city-loc-178)
  (= (road-length city-loc-293 city-loc-178) 12)
  ; 125,453 -> 113,341
  (road city-loc-178 city-loc-293)
  (= (road-length city-loc-178 city-loc-293) 12)
  ; 113,341 -> 24,295
  (road city-loc-293 city-loc-212)
  (= (road-length city-loc-293 city-loc-212) 10)
  ; 24,295 -> 113,341
  (road city-loc-212 city-loc-293)
  (= (road-length city-loc-212 city-loc-293) 10)
  ; 113,341 -> 137,209
  (road city-loc-293 city-loc-250)
  (= (road-length city-loc-293 city-loc-250) 14)
  ; 137,209 -> 113,341
  (road city-loc-250 city-loc-293)
  (= (road-length city-loc-250 city-loc-293) 14)
  ; 1754,1727 -> 1680,1813
  (road city-loc-294 city-loc-6)
  (= (road-length city-loc-294 city-loc-6) 12)
  ; 1680,1813 -> 1754,1727
  (road city-loc-6 city-loc-294)
  (= (road-length city-loc-6 city-loc-294) 12)
  ; 1754,1727 -> 1815,1834
  (road city-loc-294 city-loc-35)
  (= (road-length city-loc-294 city-loc-35) 13)
  ; 1815,1834 -> 1754,1727
  (road city-loc-35 city-loc-294)
  (= (road-length city-loc-35 city-loc-294) 13)
  ; 1754,1727 -> 1736,1614
  (road city-loc-294 city-loc-58)
  (= (road-length city-loc-294 city-loc-58) 12)
  ; 1736,1614 -> 1754,1727
  (road city-loc-58 city-loc-294)
  (= (road-length city-loc-58 city-loc-294) 12)
  ; 1754,1727 -> 1896,1676
  (road city-loc-294 city-loc-63)
  (= (road-length city-loc-294 city-loc-63) 16)
  ; 1896,1676 -> 1754,1727
  (road city-loc-63 city-loc-294)
  (= (road-length city-loc-63 city-loc-294) 16)
  ; 1813,374 -> 1715,448
  (road city-loc-295 city-loc-30)
  (= (road-length city-loc-295 city-loc-30) 13)
  ; 1715,448 -> 1813,374
  (road city-loc-30 city-loc-295)
  (= (road-length city-loc-30 city-loc-295) 13)
  ; 1813,374 -> 1682,339
  (road city-loc-295 city-loc-55)
  (= (road-length city-loc-295 city-loc-55) 14)
  ; 1682,339 -> 1813,374
  (road city-loc-55 city-loc-295)
  (= (road-length city-loc-55 city-loc-295) 14)
  ; 1813,374 -> 1917,436
  (road city-loc-295 city-loc-90)
  (= (road-length city-loc-295 city-loc-90) 13)
  ; 1917,436 -> 1813,374
  (road city-loc-90 city-loc-295)
  (= (road-length city-loc-90 city-loc-295) 13)
  ; 1813,374 -> 1900,323
  (road city-loc-295 city-loc-136)
  (= (road-length city-loc-295 city-loc-136) 11)
  ; 1900,323 -> 1813,374
  (road city-loc-136 city-loc-295)
  (= (road-length city-loc-136 city-loc-295) 11)
  ; 299,2157 -> 411,2236
  (road city-loc-296 city-loc-147)
  (= (road-length city-loc-296 city-loc-147) 14)
  ; 411,2236 -> 299,2157
  (road city-loc-147 city-loc-296)
  (= (road-length city-loc-147 city-loc-296) 14)
  ; 299,2157 -> 384,2062
  (road city-loc-296 city-loc-167)
  (= (road-length city-loc-296 city-loc-167) 13)
  ; 384,2062 -> 299,2157
  (road city-loc-167 city-loc-296)
  (= (road-length city-loc-167 city-loc-296) 13)
  ; 299,2157 -> 205,2220
  (road city-loc-296 city-loc-249)
  (= (road-length city-loc-296 city-loc-249) 12)
  ; 205,2220 -> 299,2157
  (road city-loc-249 city-loc-296)
  (= (road-length city-loc-249 city-loc-296) 12)
  ; 299,2157 -> 188,2119
  (road city-loc-296 city-loc-267)
  (= (road-length city-loc-296 city-loc-267) 12)
  ; 188,2119 -> 299,2157
  (road city-loc-267 city-loc-296)
  (= (road-length city-loc-267 city-loc-296) 12)
  ; 2023,1238 -> 1916,1134
  (road city-loc-297 city-loc-42)
  (= (road-length city-loc-297 city-loc-42) 15)
  ; 1916,1134 -> 2023,1238
  (road city-loc-42 city-loc-297)
  (= (road-length city-loc-42 city-loc-297) 15)
  ; 2023,1238 -> 2067,1344
  (road city-loc-297 city-loc-65)
  (= (road-length city-loc-297 city-loc-65) 12)
  ; 2067,1344 -> 2023,1238
  (road city-loc-65 city-loc-297)
  (= (road-length city-loc-65 city-loc-297) 12)
  ; 2023,1238 -> 2123,1215
  (road city-loc-297 city-loc-204)
  (= (road-length city-loc-297 city-loc-204) 11)
  ; 2123,1215 -> 2023,1238
  (road city-loc-204 city-loc-297)
  (= (road-length city-loc-204 city-loc-297) 11)
  ; 2023,1238 -> 1917,1340
  (road city-loc-297 city-loc-281)
  (= (road-length city-loc-297 city-loc-281) 15)
  ; 1917,1340 -> 2023,1238
  (road city-loc-281 city-loc-297)
  (= (road-length city-loc-281 city-loc-297) 15)
  ; 122,1057 -> 222,1121
  (road city-loc-298 city-loc-46)
  (= (road-length city-loc-298 city-loc-46) 12)
  ; 222,1121 -> 122,1057
  (road city-loc-46 city-loc-298)
  (= (road-length city-loc-46 city-loc-298) 12)
  ; 122,1057 -> 193,965
  (road city-loc-298 city-loc-53)
  (= (road-length city-loc-298 city-loc-53) 12)
  ; 193,965 -> 122,1057
  (road city-loc-53 city-loc-298)
  (= (road-length city-loc-53 city-loc-298) 12)
  ; 122,1057 -> 41,1157
  (road city-loc-298 city-loc-115)
  (= (road-length city-loc-298 city-loc-115) 13)
  ; 41,1157 -> 122,1057
  (road city-loc-115 city-loc-298)
  (= (road-length city-loc-115 city-loc-298) 13)
  ; 122,1057 -> 142,1203
  (road city-loc-298 city-loc-189)
  (= (road-length city-loc-298 city-loc-189) 15)
  ; 142,1203 -> 122,1057
  (road city-loc-189 city-loc-298)
  (= (road-length city-loc-189 city-loc-298) 15)
  ; 122,1057 -> 39,966
  (road city-loc-298 city-loc-238)
  (= (road-length city-loc-298 city-loc-238) 13)
  ; 39,966 -> 122,1057
  (road city-loc-238 city-loc-298)
  (= (road-length city-loc-238 city-loc-298) 13)
  ; 1845,734 -> 1711,683
  (road city-loc-299 city-loc-7)
  (= (road-length city-loc-299 city-loc-7) 15)
  ; 1711,683 -> 1845,734
  (road city-loc-7 city-loc-299)
  (= (road-length city-loc-7 city-loc-299) 15)
  ; 1845,734 -> 1965,721
  (road city-loc-299 city-loc-70)
  (= (road-length city-loc-299 city-loc-70) 13)
  ; 1965,721 -> 1845,734
  (road city-loc-70 city-loc-299)
  (= (road-length city-loc-70 city-loc-299) 13)
  ; 1845,734 -> 1850,834
  (road city-loc-299 city-loc-73)
  (= (road-length city-loc-299 city-loc-73) 10)
  ; 1850,834 -> 1845,734
  (road city-loc-73 city-loc-299)
  (= (road-length city-loc-73 city-loc-299) 10)
  ; 1845,734 -> 1802,625
  (road city-loc-299 city-loc-256)
  (= (road-length city-loc-299 city-loc-256) 12)
  ; 1802,625 -> 1845,734
  (road city-loc-256 city-loc-299)
  (= (road-length city-loc-256 city-loc-299) 12)
  ; 346,504 -> 389,381
  (road city-loc-300 city-loc-2)
  (= (road-length city-loc-300 city-loc-2) 13)
  ; 389,381 -> 346,504
  (road city-loc-2 city-loc-300)
  (= (road-length city-loc-2 city-loc-300) 13)
  ; 346,504 -> 252,607
  (road city-loc-300 city-loc-23)
  (= (road-length city-loc-300 city-loc-23) 14)
  ; 252,607 -> 346,504
  (road city-loc-23 city-loc-300)
  (= (road-length city-loc-23 city-loc-300) 14)
  ; 346,504 -> 261,434
  (road city-loc-300 city-loc-111)
  (= (road-length city-loc-300 city-loc-111) 11)
  ; 261,434 -> 346,504
  (road city-loc-111 city-loc-300)
  (= (road-length city-loc-111 city-loc-300) 11)
  ; 346,504 -> 464,570
  (road city-loc-300 city-loc-135)
  (= (road-length city-loc-300 city-loc-135) 14)
  ; 464,570 -> 346,504
  (road city-loc-135 city-loc-300)
  (= (road-length city-loc-135 city-loc-300) 14)
  ; 738,1197 -> 637,1210
  (road city-loc-301 city-loc-28)
  (= (road-length city-loc-301 city-loc-28) 11)
  ; 637,1210 -> 738,1197
  (road city-loc-28 city-loc-301)
  (= (road-length city-loc-28 city-loc-301) 11)
  ; 738,1197 -> 827,1147
  (road city-loc-301 city-loc-44)
  (= (road-length city-loc-301 city-loc-44) 11)
  ; 827,1147 -> 738,1197
  (road city-loc-44 city-loc-301)
  (= (road-length city-loc-44 city-loc-301) 11)
  ; 738,1197 -> 641,1108
  (road city-loc-301 city-loc-50)
  (= (road-length city-loc-301 city-loc-50) 14)
  ; 641,1108 -> 738,1197
  (road city-loc-50 city-loc-301)
  (= (road-length city-loc-50 city-loc-301) 14)
  ; 738,1197 -> 741,1343
  (road city-loc-301 city-loc-128)
  (= (road-length city-loc-301 city-loc-128) 15)
  ; 741,1343 -> 738,1197
  (road city-loc-128 city-loc-301)
  (= (road-length city-loc-128 city-loc-301) 15)
  ; 1020,2093 -> 1086,2218
  (road city-loc-302 city-loc-13)
  (= (road-length city-loc-302 city-loc-13) 15)
  ; 1086,2218 -> 1020,2093
  (road city-loc-13 city-loc-302)
  (= (road-length city-loc-13 city-loc-302) 15)
  ; 1020,2093 -> 1090,2020
  (road city-loc-302 city-loc-45)
  (= (road-length city-loc-302 city-loc-45) 11)
  ; 1090,2020 -> 1020,2093
  (road city-loc-45 city-loc-302)
  (= (road-length city-loc-45 city-loc-302) 11)
  ; 1020,2093 -> 892,2018
  (road city-loc-302 city-loc-158)
  (= (road-length city-loc-302 city-loc-158) 15)
  ; 892,2018 -> 1020,2093
  (road city-loc-158 city-loc-302)
  (= (road-length city-loc-158 city-loc-302) 15)
  ; 1020,2093 -> 919,2121
  (road city-loc-302 city-loc-195)
  (= (road-length city-loc-302 city-loc-195) 11)
  ; 919,2121 -> 1020,2093
  (road city-loc-195 city-loc-302)
  (= (road-length city-loc-195 city-loc-302) 11)
  ; 1020,2093 -> 990,1971
  (road city-loc-302 city-loc-254)
  (= (road-length city-loc-302 city-loc-254) 13)
  ; 990,1971 -> 1020,2093
  (road city-loc-254 city-loc-302)
  (= (road-length city-loc-254 city-loc-302) 13)
  ; 847,363 -> 946,471
  (road city-loc-303 city-loc-26)
  (= (road-length city-loc-303 city-loc-26) 15)
  ; 946,471 -> 847,363
  (road city-loc-26 city-loc-303)
  (= (road-length city-loc-26 city-loc-303) 15)
  ; 847,363 -> 917,264
  (road city-loc-303 city-loc-67)
  (= (road-length city-loc-303 city-loc-67) 13)
  ; 917,264 -> 847,363
  (road city-loc-67 city-loc-303)
  (= (road-length city-loc-67 city-loc-303) 13)
  ; 847,363 -> 787,470
  (road city-loc-303 city-loc-172)
  (= (road-length city-loc-303 city-loc-172) 13)
  ; 787,470 -> 847,363
  (road city-loc-172 city-loc-303)
  (= (road-length city-loc-172 city-loc-303) 13)
  ; 847,363 -> 805,264
  (road city-loc-303 city-loc-181)
  (= (road-length city-loc-303 city-loc-181) 11)
  ; 805,264 -> 847,363
  (road city-loc-181 city-loc-303)
  (= (road-length city-loc-181 city-loc-303) 11)
  ; 468,1336 -> 324,1316
  (road city-loc-304 city-loc-133)
  (= (road-length city-loc-304 city-loc-133) 15)
  ; 324,1316 -> 468,1336
  (road city-loc-133 city-loc-304)
  (= (road-length city-loc-133 city-loc-304) 15)
  ; 468,1336 -> 571,1293
  (road city-loc-304 city-loc-134)
  (= (road-length city-loc-304 city-loc-134) 12)
  ; 571,1293 -> 468,1336
  (road city-loc-134 city-loc-304)
  (= (road-length city-loc-134 city-loc-304) 12)
  ; 468,1336 -> 496,1183
  (road city-loc-304 city-loc-229)
  (= (road-length city-loc-304 city-loc-229) 16)
  ; 496,1183 -> 468,1336
  (road city-loc-229 city-loc-304)
  (= (road-length city-loc-229 city-loc-304) 16)
  ; 468,1336 -> 416,1425
  (road city-loc-304 city-loc-258)
  (= (road-length city-loc-304 city-loc-258) 11)
  ; 416,1425 -> 468,1336
  (road city-loc-258 city-loc-304)
  (= (road-length city-loc-258 city-loc-304) 11)
  ; 1681,1016 -> 1570,1060
  (road city-loc-305 city-loc-173)
  (= (road-length city-loc-305 city-loc-173) 12)
  ; 1570,1060 -> 1681,1016
  (road city-loc-173 city-loc-305)
  (= (road-length city-loc-173 city-loc-305) 12)
  ; 1681,1016 -> 1727,1109
  (road city-loc-305 city-loc-177)
  (= (road-length city-loc-305 city-loc-177) 11)
  ; 1727,1109 -> 1681,1016
  (road city-loc-177 city-loc-305)
  (= (road-length city-loc-177 city-loc-305) 11)
  ; 1681,1016 -> 1769,892
  (road city-loc-305 city-loc-180)
  (= (road-length city-loc-305 city-loc-180) 16)
  ; 1769,892 -> 1681,1016
  (road city-loc-180 city-loc-305)
  (= (road-length city-loc-180 city-loc-305) 16)
  ; 1704,1976 -> 1776,2046
  (road city-loc-306 city-loc-5)
  (= (road-length city-loc-306 city-loc-5) 10)
  ; 1776,2046 -> 1704,1976
  (road city-loc-5 city-loc-306)
  (= (road-length city-loc-5 city-loc-306) 10)
  ; 1704,1976 -> 1617,1897
  (road city-loc-306 city-loc-14)
  (= (road-length city-loc-306 city-loc-14) 12)
  ; 1617,1897 -> 1704,1976
  (road city-loc-14 city-loc-306)
  (= (road-length city-loc-14 city-loc-306) 12)
  ; 1704,1976 -> 1808,1951
  (road city-loc-306 city-loc-86)
  (= (road-length city-loc-306 city-loc-86) 11)
  ; 1808,1951 -> 1704,1976
  (road city-loc-86 city-loc-306)
  (= (road-length city-loc-86 city-loc-306) 11)
  ; 1704,1976 -> 1619,2033
  (road city-loc-306 city-loc-137)
  (= (road-length city-loc-306 city-loc-137) 11)
  ; 1619,2033 -> 1704,1976
  (road city-loc-137 city-loc-306)
  (= (road-length city-loc-137 city-loc-306) 11)
  ; 526,1805 -> 470,1689
  (road city-loc-307 city-loc-54)
  (= (road-length city-loc-307 city-loc-54) 13)
  ; 470,1689 -> 526,1805
  (road city-loc-54 city-loc-307)
  (= (road-length city-loc-54 city-loc-307) 13)
  ; 526,1805 -> 642,1798
  (road city-loc-307 city-loc-66)
  (= (road-length city-loc-307 city-loc-66) 12)
  ; 642,1798 -> 526,1805
  (road city-loc-66 city-loc-307)
  (= (road-length city-loc-66 city-loc-307) 12)
  ; 526,1805 -> 387,1776
  (road city-loc-307 city-loc-176)
  (= (road-length city-loc-307 city-loc-176) 15)
  ; 387,1776 -> 526,1805
  (road city-loc-176 city-loc-307)
  (= (road-length city-loc-176 city-loc-307) 15)
  ; 526,1805 -> 494,1915
  (road city-loc-307 city-loc-230)
  (= (road-length city-loc-307 city-loc-230) 12)
  ; 494,1915 -> 526,1805
  (road city-loc-230 city-loc-307)
  (= (road-length city-loc-230 city-loc-307) 12)
  ; 979,2207 -> 1086,2218
  (road city-loc-308 city-loc-13)
  (= (road-length city-loc-308 city-loc-13) 11)
  ; 1086,2218 -> 979,2207
  (road city-loc-13 city-loc-308)
  (= (road-length city-loc-13 city-loc-308) 11)
  ; 979,2207 -> 919,2121
  (road city-loc-308 city-loc-195)
  (= (road-length city-loc-308 city-loc-195) 11)
  ; 919,2121 -> 979,2207
  (road city-loc-195 city-loc-308)
  (= (road-length city-loc-195 city-loc-308) 11)
  ; 979,2207 -> 831,2218
  (road city-loc-308 city-loc-215)
  (= (road-length city-loc-308 city-loc-215) 15)
  ; 831,2218 -> 979,2207
  (road city-loc-215 city-loc-308)
  (= (road-length city-loc-215 city-loc-308) 15)
  ; 979,2207 -> 1020,2093
  (road city-loc-308 city-loc-302)
  (= (road-length city-loc-308 city-loc-302) 13)
  ; 1020,2093 -> 979,2207
  (road city-loc-302 city-loc-308)
  (= (road-length city-loc-302 city-loc-308) 13)
  ; 2158,11 -> 2247,73
  (road city-loc-309 city-loc-38)
  (= (road-length city-loc-309 city-loc-38) 11)
  ; 2247,73 -> 2158,11
  (road city-loc-38 city-loc-309)
  (= (road-length city-loc-38 city-loc-309) 11)
  ; 2158,11 -> 2045,79
  (road city-loc-309 city-loc-119)
  (= (road-length city-loc-309 city-loc-119) 14)
  ; 2045,79 -> 2158,11
  (road city-loc-119 city-loc-309)
  (= (road-length city-loc-119 city-loc-309) 14)
  ; 1476,1550 -> 1455,1438
  (road city-loc-310 city-loc-8)
  (= (road-length city-loc-310 city-loc-8) 12)
  ; 1455,1438 -> 1476,1550
  (road city-loc-8 city-loc-310)
  (= (road-length city-loc-8 city-loc-310) 12)
  ; 1476,1550 -> 1586,1568
  (road city-loc-310 city-loc-33)
  (= (road-length city-loc-310 city-loc-33) 12)
  ; 1586,1568 -> 1476,1550
  (road city-loc-33 city-loc-310)
  (= (road-length city-loc-33 city-loc-310) 12)
  ; 1476,1550 -> 1382,1598
  (road city-loc-310 city-loc-62)
  (= (road-length city-loc-310 city-loc-62) 11)
  ; 1382,1598 -> 1476,1550
  (road city-loc-62 city-loc-310)
  (= (road-length city-loc-62 city-loc-310) 11)
  ; 1476,1550 -> 1353,1468
  (road city-loc-310 city-loc-271)
  (= (road-length city-loc-310 city-loc-271) 15)
  ; 1353,1468 -> 1476,1550
  (road city-loc-271 city-loc-310)
  (= (road-length city-loc-271 city-loc-310) 15)
  ; 563,299 -> 550,178
  (road city-loc-311 city-loc-96)
  (= (road-length city-loc-311 city-loc-96) 13)
  ; 550,178 -> 563,299
  (road city-loc-96 city-loc-311)
  (= (road-length city-loc-96 city-loc-311) 13)
  ; 563,299 -> 508,395
  (road city-loc-311 city-loc-98)
  (= (road-length city-loc-311 city-loc-98) 12)
  ; 508,395 -> 563,299
  (road city-loc-98 city-loc-311)
  (= (road-length city-loc-98 city-loc-311) 12)
  ; 563,299 -> 698,261
  (road city-loc-311 city-loc-100)
  (= (road-length city-loc-311 city-loc-100) 14)
  ; 698,261 -> 563,299
  (road city-loc-100 city-loc-311)
  (= (road-length city-loc-100 city-loc-311) 14)
  ; 563,299 -> 449,264
  (road city-loc-311 city-loc-160)
  (= (road-length city-loc-311 city-loc-160) 12)
  ; 449,264 -> 563,299
  (road city-loc-160 city-loc-311)
  (= (road-length city-loc-160 city-loc-311) 12)
  ; 563,299 -> 664,397
  (road city-loc-311 city-loc-260)
  (= (road-length city-loc-311 city-loc-260) 15)
  ; 664,397 -> 563,299
  (road city-loc-260 city-loc-311)
  (= (road-length city-loc-260 city-loc-311) 15)
  ; 1692,6 -> 1578,49
  (road city-loc-312 city-loc-122)
  (= (road-length city-loc-312 city-loc-122) 13)
  ; 1578,49 -> 1692,6
  (road city-loc-122 city-loc-312)
  (= (road-length city-loc-122 city-loc-312) 13)
  ; 1692,6 -> 1673,109
  (road city-loc-312 city-loc-169)
  (= (road-length city-loc-312 city-loc-169) 11)
  ; 1673,109 -> 1692,6
  (road city-loc-169 city-loc-312)
  (= (road-length city-loc-169 city-loc-312) 11)
  ; 1692,6 -> 1782,86
  (road city-loc-312 city-loc-188)
  (= (road-length city-loc-312 city-loc-188) 12)
  ; 1782,86 -> 1692,6
  (road city-loc-188 city-loc-312)
  (= (road-length city-loc-188 city-loc-312) 12)
  ; 2112,1034 -> 2187,962
  (road city-loc-313 city-loc-68)
  (= (road-length city-loc-313 city-loc-68) 11)
  ; 2187,962 -> 2112,1034
  (road city-loc-68 city-loc-313)
  (= (road-length city-loc-68 city-loc-313) 11)
  ; 2112,1034 -> 2179,1124
  (road city-loc-313 city-loc-78)
  (= (road-length city-loc-313 city-loc-78) 12)
  ; 2179,1124 -> 2112,1034
  (road city-loc-78 city-loc-313)
  (= (road-length city-loc-78 city-loc-313) 12)
  ; 2112,1034 -> 2096,916
  (road city-loc-313 city-loc-179)
  (= (road-length city-loc-313 city-loc-179) 12)
  ; 2096,916 -> 2112,1034
  (road city-loc-179 city-loc-313)
  (= (road-length city-loc-179 city-loc-313) 12)
  ; 2112,1034 -> 2015,1062
  (road city-loc-313 city-loc-194)
  (= (road-length city-loc-313 city-loc-194) 11)
  ; 2015,1062 -> 2112,1034
  (road city-loc-194 city-loc-313)
  (= (road-length city-loc-194 city-loc-313) 11)
  ; 2241,1528 -> 2188,1640
  (road city-loc-314 city-loc-9)
  (= (road-length city-loc-314 city-loc-9) 13)
  ; 2188,1640 -> 2241,1528
  (road city-loc-9 city-loc-314)
  (= (road-length city-loc-9 city-loc-314) 13)
  ; 2241,1528 -> 2158,1452
  (road city-loc-314 city-loc-168)
  (= (road-length city-loc-314 city-loc-168) 12)
  ; 2158,1452 -> 2241,1528
  (road city-loc-168 city-loc-314)
  (= (road-length city-loc-168 city-loc-314) 12)
  ; 2241,1528 -> 2103,1556
  (road city-loc-314 city-loc-240)
  (= (road-length city-loc-314 city-loc-240) 15)
  ; 2103,1556 -> 2241,1528
  (road city-loc-240 city-loc-314)
  (= (road-length city-loc-240 city-loc-314) 15)
  ; 617,22 -> 726,81
  (road city-loc-315 city-loc-25)
  (= (road-length city-loc-315 city-loc-25) 13)
  ; 726,81 -> 617,22
  (road city-loc-25 city-loc-315)
  (= (road-length city-loc-25 city-loc-315) 13)
  ; 617,22 -> 533,79
  (road city-loc-315 city-loc-145)
  (= (road-length city-loc-315 city-loc-145) 11)
  ; 533,79 -> 617,22
  (road city-loc-145 city-loc-315)
  (= (road-length city-loc-145 city-loc-315) 11)
  ; 847,14 -> 946,28
  (road city-loc-316 city-loc-24)
  (= (road-length city-loc-316 city-loc-24) 10)
  ; 946,28 -> 847,14
  (road city-loc-24 city-loc-316)
  (= (road-length city-loc-24 city-loc-316) 10)
  ; 847,14 -> 726,81
  (road city-loc-316 city-loc-25)
  (= (road-length city-loc-316 city-loc-25) 14)
  ; 726,81 -> 847,14
  (road city-loc-25 city-loc-316)
  (= (road-length city-loc-25 city-loc-316) 14)
  ; 847,14 -> 874,136
  (road city-loc-316 city-loc-199)
  (= (road-length city-loc-316 city-loc-199) 13)
  ; 874,136 -> 847,14
  (road city-loc-199 city-loc-316)
  (= (road-length city-loc-199 city-loc-316) 13)
  ; 651,149 -> 726,81
  (road city-loc-317 city-loc-25)
  (= (road-length city-loc-317 city-loc-25) 11)
  ; 726,81 -> 651,149
  (road city-loc-25 city-loc-317)
  (= (road-length city-loc-25 city-loc-317) 11)
  ; 651,149 -> 550,178
  (road city-loc-317 city-loc-96)
  (= (road-length city-loc-317 city-loc-96) 11)
  ; 550,178 -> 651,149
  (road city-loc-96 city-loc-317)
  (= (road-length city-loc-96 city-loc-317) 11)
  ; 651,149 -> 698,261
  (road city-loc-317 city-loc-100)
  (= (road-length city-loc-317 city-loc-100) 13)
  ; 698,261 -> 651,149
  (road city-loc-100 city-loc-317)
  (= (road-length city-loc-100 city-loc-317) 13)
  ; 651,149 -> 533,79
  (road city-loc-317 city-loc-145)
  (= (road-length city-loc-317 city-loc-145) 14)
  ; 533,79 -> 651,149
  (road city-loc-145 city-loc-317)
  (= (road-length city-loc-145 city-loc-317) 14)
  ; 651,149 -> 617,22
  (road city-loc-317 city-loc-315)
  (= (road-length city-loc-317 city-loc-315) 14)
  ; 617,22 -> 651,149
  (road city-loc-315 city-loc-317)
  (= (road-length city-loc-315 city-loc-317) 14)
  ; 404,1237 -> 339,1154
  (road city-loc-318 city-loc-108)
  (= (road-length city-loc-318 city-loc-108) 11)
  ; 339,1154 -> 404,1237
  (road city-loc-108 city-loc-318)
  (= (road-length city-loc-108 city-loc-318) 11)
  ; 404,1237 -> 324,1316
  (road city-loc-318 city-loc-133)
  (= (road-length city-loc-318 city-loc-133) 12)
  ; 324,1316 -> 404,1237
  (road city-loc-133 city-loc-318)
  (= (road-length city-loc-133 city-loc-318) 12)
  ; 404,1237 -> 496,1183
  (road city-loc-318 city-loc-229)
  (= (road-length city-loc-318 city-loc-229) 11)
  ; 496,1183 -> 404,1237
  (road city-loc-229 city-loc-318)
  (= (road-length city-loc-229 city-loc-318) 11)
  ; 404,1237 -> 468,1336
  (road city-loc-318 city-loc-304)
  (= (road-length city-loc-318 city-loc-304) 12)
  ; 468,1336 -> 404,1237
  (road city-loc-304 city-loc-318)
  (= (road-length city-loc-304 city-loc-318) 12)
  ; 1324,358 -> 1472,344
  (road city-loc-319 city-loc-91)
  (= (road-length city-loc-319 city-loc-91) 15)
  ; 1472,344 -> 1324,358
  (road city-loc-91 city-loc-319)
  (= (road-length city-loc-91 city-loc-319) 15)
  ; 1324,358 -> 1352,472
  (road city-loc-319 city-loc-107)
  (= (road-length city-loc-319 city-loc-107) 12)
  ; 1352,472 -> 1324,358
  (road city-loc-107 city-loc-319)
  (= (road-length city-loc-107 city-loc-319) 12)
  ; 1324,358 -> 1181,400
  (road city-loc-319 city-loc-132)
  (= (road-length city-loc-319 city-loc-132) 15)
  ; 1181,400 -> 1324,358
  (road city-loc-132 city-loc-319)
  (= (road-length city-loc-132 city-loc-319) 15)
  ; 1324,358 -> 1330,242
  (road city-loc-319 city-loc-210)
  (= (road-length city-loc-319 city-loc-210) 12)
  ; 1330,242 -> 1324,358
  (road city-loc-210 city-loc-319)
  (= (road-length city-loc-210 city-loc-319) 12)
  ; 1324,358 -> 1252,475
  (road city-loc-319 city-loc-291)
  (= (road-length city-loc-319 city-loc-291) 14)
  ; 1252,475 -> 1324,358
  (road city-loc-291 city-loc-319)
  (= (road-length city-loc-291 city-loc-319) 14)
  ; 1070,669 -> 1173,693
  (road city-loc-320 city-loc-105)
  (= (road-length city-loc-320 city-loc-105) 11)
  ; 1173,693 -> 1070,669
  (road city-loc-105 city-loc-320)
  (= (road-length city-loc-105 city-loc-320) 11)
  ; 1070,669 -> 984,575
  (road city-loc-320 city-loc-127)
  (= (road-length city-loc-320 city-loc-127) 13)
  ; 984,575 -> 1070,669
  (road city-loc-127 city-loc-320)
  (= (road-length city-loc-127 city-loc-320) 13)
  ; 1070,669 -> 1067,771
  (road city-loc-320 city-loc-182)
  (= (road-length city-loc-320 city-loc-182) 11)
  ; 1067,771 -> 1070,669
  (road city-loc-182 city-loc-320)
  (= (road-length city-loc-182 city-loc-320) 11)
  ; 1648,920 -> 1632,803
  (road city-loc-321 city-loc-124)
  (= (road-length city-loc-321 city-loc-124) 12)
  ; 1632,803 -> 1648,920
  (road city-loc-124 city-loc-321)
  (= (road-length city-loc-124 city-loc-321) 12)
  ; 1648,920 -> 1769,892
  (road city-loc-321 city-loc-180)
  (= (road-length city-loc-321 city-loc-180) 13)
  ; 1769,892 -> 1648,920
  (road city-loc-180 city-loc-321)
  (= (road-length city-loc-180 city-loc-321) 13)
  ; 1648,920 -> 1500,882
  (road city-loc-321 city-loc-203)
  (= (road-length city-loc-321 city-loc-203) 16)
  ; 1500,882 -> 1648,920
  (road city-loc-203 city-loc-321)
  (= (road-length city-loc-203 city-loc-321) 16)
  ; 1648,920 -> 1681,1016
  (road city-loc-321 city-loc-305)
  (= (road-length city-loc-321 city-loc-305) 11)
  ; 1681,1016 -> 1648,920
  (road city-loc-305 city-loc-321)
  (= (road-length city-loc-305 city-loc-321) 11)
  (at package-1 city-loc-51)
  (at package-2 city-loc-97)
  (at package-3 city-loc-186)
  (at package-4 city-loc-135)
  (at package-5 city-loc-189)
  (at package-6 city-loc-83)
  (at package-7 city-loc-147)
  (at package-8 city-loc-149)
  (at package-9 city-loc-108)
  (at package-10 city-loc-192)
  (at package-11 city-loc-45)
  (at package-12 city-loc-126)
  (at package-13 city-loc-115)
  (at package-14 city-loc-60)
  (at package-15 city-loc-259)
  (at package-16 city-loc-137)
  (at package-17 city-loc-311)
  (at package-18 city-loc-199)
  (at package-19 city-loc-24)
  (at package-20 city-loc-319)
  (at package-21 city-loc-91)
  (at package-22 city-loc-241)
  (at package-23 city-loc-76)
  (at package-24 city-loc-280)
  (at package-25 city-loc-155)
  (at package-26 city-loc-55)
  (at package-27 city-loc-213)
  (at package-28 city-loc-9)
  (at package-29 city-loc-318)
  (at package-30 city-loc-189)
  (at package-31 city-loc-78)
  (at package-32 city-loc-252)
  (at package-33 city-loc-228)
  (at package-34 city-loc-286)
  (at package-35 city-loc-54)
  (at package-36 city-loc-302)
  (at package-37 city-loc-165)
  (at package-38 city-loc-292)
  (at package-39 city-loc-238)
  (at package-40 city-loc-97)
  (at package-41 city-loc-268)
  (at package-42 city-loc-228)
  (at package-43 city-loc-308)
  (at package-44 city-loc-107)
  (at package-45 city-loc-147)
  (at package-46 city-loc-312)
  (at package-47 city-loc-123)
  (at package-48 city-loc-2)
  (at package-49 city-loc-74)
  (at package-50 city-loc-106)
  (at package-51 city-loc-287)
  (at package-52 city-loc-17)
  (at package-53 city-loc-223)
  (at package-54 city-loc-156)
  (at package-55 city-loc-276)
  (at package-56 city-loc-20)
  (at package-57 city-loc-42)
  (at package-58 city-loc-106)
  (at package-59 city-loc-167)
  (at package-60 city-loc-231)
  (at package-61 city-loc-183)
  (at package-62 city-loc-54)
  (at package-63 city-loc-277)
  (at package-64 city-loc-117)
  (at package-65 city-loc-90)
  (at package-66 city-loc-306)
  (at package-67 city-loc-153)
  (at package-68 city-loc-118)
  (at package-69 city-loc-312)
  (at package-70 city-loc-170)
  (at package-71 city-loc-129)
  (at package-72 city-loc-253)
  (at package-73 city-loc-108)
  (at package-74 city-loc-287)
  (at package-75 city-loc-284)
  (at package-76 city-loc-210)
  (at package-77 city-loc-16)
  (at package-78 city-loc-286)
  (at package-79 city-loc-96)
  (at package-80 city-loc-124)
  (at package-81 city-loc-144)
  (at package-82 city-loc-1)
  (at package-83 city-loc-122)
  (at package-84 city-loc-90)
  (at package-85 city-loc-23)
  (at package-86 city-loc-287)
  (at package-87 city-loc-316)
  (at package-88 city-loc-250)
  (at package-89 city-loc-222)
  (at package-90 city-loc-104)
  (at package-91 city-loc-202)
  (at package-92 city-loc-113)
  (at package-93 city-loc-250)
  (at package-94 city-loc-99)
  (at package-95 city-loc-1)
  (at package-96 city-loc-87)
  (at package-97 city-loc-111)
  (at package-98 city-loc-132)
  (at package-99 city-loc-208)
  (at package-100 city-loc-250)
  (at package-101 city-loc-297)
  (at package-102 city-loc-18)
  (at package-103 city-loc-160)
  (at package-104 city-loc-260)
  (at package-105 city-loc-177)
  (at package-106 city-loc-314)
  (at package-107 city-loc-17)
  (at package-108 city-loc-225)
  (at package-109 city-loc-136)
  (at package-110 city-loc-16)
  (at package-111 city-loc-85)
  (at package-112 city-loc-238)
  (at package-113 city-loc-1)
  (at package-114 city-loc-175)
  (at package-115 city-loc-207)
  (at package-116 city-loc-175)
  (at package-117 city-loc-136)
  (at package-118 city-loc-33)
  (at package-119 city-loc-218)
  (at package-120 city-loc-86)
  (at package-121 city-loc-79)
  (at package-122 city-loc-314)
  (at package-123 city-loc-294)
  (at package-124 city-loc-228)
  (at package-125 city-loc-115)
  (at package-126 city-loc-40)
  (at package-127 city-loc-111)
  (at package-128 city-loc-131)
  (at package-129 city-loc-227)
  (at package-130 city-loc-73)
  (at package-131 city-loc-161)
  (at package-132 city-loc-32)
  (at package-133 city-loc-20)
  (at package-134 city-loc-239)
  (at package-135 city-loc-134)
  (at package-136 city-loc-166)
  (at package-137 city-loc-29)
  (at package-138 city-loc-244)
  (at package-139 city-loc-194)
  (at package-140 city-loc-177)
  (at package-141 city-loc-88)
  (at package-142 city-loc-169)
  (at package-143 city-loc-4)
  (at package-144 city-loc-310)
  (at package-145 city-loc-34)
  (at package-146 city-loc-128)
  (at package-147 city-loc-178)
  (at package-148 city-loc-50)
  (at package-149 city-loc-248)
  (at package-150 city-loc-31)
  (at package-151 city-loc-125)
  (at package-152 city-loc-272)
  (at package-153 city-loc-235)
  (at package-154 city-loc-282)
  (at package-155 city-loc-251)
  (at package-156 city-loc-57)
  (at package-157 city-loc-275)
  (at package-158 city-loc-214)
  (at package-159 city-loc-287)
  (at package-160 city-loc-11)
  (at package-161 city-loc-242)
  (at package-162 city-loc-18)
  (at package-163 city-loc-232)
  (at package-164 city-loc-192)
  (at package-165 city-loc-235)
  (at package-166 city-loc-214)
  (at package-167 city-loc-14)
  (at package-168 city-loc-204)
  (at package-169 city-loc-37)
  (at package-170 city-loc-21)
  (at package-171 city-loc-220)
  (at package-172 city-loc-188)
  (at package-173 city-loc-2)
  (at package-174 city-loc-173)
  (at package-175 city-loc-233)
  (at package-176 city-loc-127)
  (at package-177 city-loc-154)
  (at package-178 city-loc-183)
  (at package-179 city-loc-124)
  (at package-180 city-loc-27)
  (at package-181 city-loc-225)
  (at package-182 city-loc-52)
  (at package-183 city-loc-19)
  (at package-184 city-loc-57)
  (at package-185 city-loc-68)
  (at package-186 city-loc-115)
  (at package-187 city-loc-88)
  (at package-188 city-loc-178)
  (at package-189 city-loc-101)
  (at package-190 city-loc-186)
  (at package-191 city-loc-76)
  (at package-192 city-loc-71)
  (at package-193 city-loc-121)
  (at package-194 city-loc-117)
  (at package-195 city-loc-274)
  (at package-196 city-loc-308)
  (at package-197 city-loc-118)
  (at package-198 city-loc-65)
  (at package-199 city-loc-287)
  (at package-200 city-loc-70)
  (at package-201 city-loc-208)
  (at package-202 city-loc-317)
  (at package-203 city-loc-134)
  (at package-204 city-loc-290)
  (at package-205 city-loc-248)
  (at package-206 city-loc-293)
  (at package-207 city-loc-36)
  (at package-208 city-loc-272)
  (at package-209 city-loc-203)
  (at package-210 city-loc-226)
  (at package-211 city-loc-17)
  (at package-212 city-loc-144)
  (at package-213 city-loc-80)
  (at package-214 city-loc-82)
  (at package-215 city-loc-201)
  (at package-216 city-loc-273)
  (at package-217 city-loc-206)
  (at package-218 city-loc-215)
  (at package-219 city-loc-164)
  (at package-220 city-loc-223)
  (at package-221 city-loc-310)
  (at package-222 city-loc-50)
  (at package-223 city-loc-103)
  (at package-224 city-loc-220)
  (at package-225 city-loc-22)
  (at package-226 city-loc-90)
  (at package-227 city-loc-75)
  (at package-228 city-loc-218)
  (at package-229 city-loc-177)
  (at package-230 city-loc-290)
  (at package-231 city-loc-174)
  (at package-232 city-loc-173)
  (at package-233 city-loc-289)
  (at package-234 city-loc-280)
  (at package-235 city-loc-152)
  (at package-236 city-loc-112)
  (at package-237 city-loc-22)
  (at package-238 city-loc-198)
  (at package-239 city-loc-72)
  (at package-240 city-loc-5)
  (at package-241 city-loc-277)
  (at package-242 city-loc-100)
  (at package-243 city-loc-166)
  (at package-244 city-loc-259)
  (at package-245 city-loc-248)
  (at package-246 city-loc-308)
  (at package-247 city-loc-168)
  (at package-248 city-loc-189)
  (at package-249 city-loc-123)
  (at package-250 city-loc-129)
  (at package-251 city-loc-128)
  (at package-252 city-loc-219)
  (at package-253 city-loc-151)
  (at package-254 city-loc-174)
  (at package-255 city-loc-208)
  (at package-256 city-loc-96)
  (at package-257 city-loc-8)
  (at package-258 city-loc-15)
  (at package-259 city-loc-159)
  (at package-260 city-loc-99)
  (at package-261 city-loc-2)
  (at package-262 city-loc-48)
  (at package-263 city-loc-138)
  (at package-264 city-loc-268)
  (at package-265 city-loc-248)
  (at package-266 city-loc-298)
  (at package-267 city-loc-185)
  (at package-268 city-loc-237)
  (at package-269 city-loc-142)
  (at package-270 city-loc-156)
  (at package-271 city-loc-223)
  (at package-272 city-loc-81)
  (at package-273 city-loc-317)
  (at package-274 city-loc-171)
  (at package-275 city-loc-134)
  (at package-276 city-loc-27)
  (at package-277 city-loc-265)
  (at package-278 city-loc-134)
  (at package-279 city-loc-208)
  (at package-280 city-loc-138)
  (at package-281 city-loc-143)
  (at package-282 city-loc-106)
  (at package-283 city-loc-81)
  (at package-284 city-loc-38)
  (at package-285 city-loc-98)
  (at package-286 city-loc-297)
  (at package-287 city-loc-274)
  (at package-288 city-loc-248)
  (at package-289 city-loc-109)
  (at package-290 city-loc-183)
  (at package-291 city-loc-289)
  (at package-292 city-loc-155)
  (at package-293 city-loc-45)
  (at package-294 city-loc-106)
  (at package-295 city-loc-298)
  (at package-296 city-loc-36)
  (at package-297 city-loc-262)
  (at package-298 city-loc-252)
  (at package-299 city-loc-161)
  (at package-300 city-loc-219)
  (at package-301 city-loc-258)
  (at package-302 city-loc-104)
  (at package-303 city-loc-92)
  (at package-304 city-loc-195)
  (at package-305 city-loc-248)
  (at package-306 city-loc-237)
  (at package-307 city-loc-177)
  (at package-308 city-loc-102)
  (at package-309 city-loc-165)
  (at package-310 city-loc-175)
  (at package-311 city-loc-242)
  (at package-312 city-loc-290)
  (at package-313 city-loc-274)
  (at package-314 city-loc-159)
  (at package-315 city-loc-156)
  (at package-316 city-loc-319)
  (at package-317 city-loc-46)
  (at package-318 city-loc-129)
  (at package-319 city-loc-270)
  (at package-320 city-loc-280)
  (at package-321 city-loc-198)
  (at truck-1 city-loc-103)
  (capacity truck-1 capacity-2)
  (at truck-2 city-loc-250)
  (capacity truck-2 capacity-2)
  (at truck-3 city-loc-269)
  (capacity truck-3 capacity-2)
  (at truck-4 city-loc-67)
  (capacity truck-4 capacity-4)
  (at truck-5 city-loc-25)
  (capacity truck-5 capacity-3)
  (at truck-6 city-loc-309)
  (capacity truck-6 capacity-2)
  (at truck-7 city-loc-167)
  (capacity truck-7 capacity-2)
  (at truck-8 city-loc-55)
  (capacity truck-8 capacity-4)
  (at truck-9 city-loc-184)
  (capacity truck-9 capacity-3)
  (at truck-10 city-loc-42)
  (capacity truck-10 capacity-2)
  (at truck-11 city-loc-80)
  (capacity truck-11 capacity-2)
  (at truck-12 city-loc-108)
  (capacity truck-12 capacity-4)
  (at truck-13 city-loc-161)
  (capacity truck-13 capacity-4)
  (at truck-14 city-loc-314)
  (capacity truck-14 capacity-4)
  (at truck-15 city-loc-48)
  (capacity truck-15 capacity-3)
  (at truck-16 city-loc-39)
  (capacity truck-16 capacity-3)
  (at truck-17 city-loc-275)
  (capacity truck-17 capacity-2)
  (at truck-18 city-loc-205)
  (capacity truck-18 capacity-3)
 )
 (:goal (and
  (at package-1 city-loc-318)
  (at package-2 city-loc-255)
  (at package-3 city-loc-267)
  (at package-4 city-loc-54)
  (at package-5 city-loc-9)
  (at package-6 city-loc-118)
  (at package-7 city-loc-209)
  (at package-8 city-loc-249)
  (at package-9 city-loc-237)
  (at package-10 city-loc-82)
  (at package-11 city-loc-278)
  (at package-12 city-loc-139)
  (at package-13 city-loc-262)
  (at package-14 city-loc-20)
  (at package-15 city-loc-245)
  (at package-16 city-loc-157)
  (at package-17 city-loc-246)
  (at package-18 city-loc-39)
  (at package-19 city-loc-174)
  (at package-20 city-loc-241)
  (at package-21 city-loc-268)
  (at package-22 city-loc-314)
  (at package-23 city-loc-319)
  (at package-24 city-loc-161)
  (at package-25 city-loc-11)
  (at package-26 city-loc-304)
  (at package-27 city-loc-277)
  (at package-28 city-loc-42)
  (at package-29 city-loc-216)
  (at package-30 city-loc-257)
  (at package-31 city-loc-89)
  (at package-32 city-loc-209)
  (at package-33 city-loc-67)
  (at package-34 city-loc-45)
  (at package-35 city-loc-175)
  (at package-36 city-loc-71)
  (at package-37 city-loc-250)
  (at package-38 city-loc-265)
  (at package-39 city-loc-133)
  (at package-40 city-loc-307)
  (at package-41 city-loc-11)
  (at package-42 city-loc-146)
  (at package-43 city-loc-194)
  (at package-44 city-loc-180)
  (at package-45 city-loc-250)
  (at package-46 city-loc-307)
  (at package-47 city-loc-163)
  (at package-48 city-loc-237)
  (at package-49 city-loc-36)
  (at package-50 city-loc-80)
  (at package-51 city-loc-217)
  (at package-52 city-loc-182)
  (at package-53 city-loc-38)
  (at package-54 city-loc-89)
  (at package-55 city-loc-290)
  (at package-56 city-loc-94)
  (at package-57 city-loc-291)
  (at package-58 city-loc-291)
  (at package-59 city-loc-271)
  (at package-60 city-loc-33)
  (at package-61 city-loc-48)
  (at package-62 city-loc-21)
  (at package-63 city-loc-129)
  (at package-64 city-loc-291)
  (at package-65 city-loc-257)
  (at package-66 city-loc-174)
  (at package-67 city-loc-299)
  (at package-68 city-loc-223)
  (at package-69 city-loc-247)
  (at package-70 city-loc-186)
  (at package-71 city-loc-17)
  (at package-72 city-loc-158)
  (at package-73 city-loc-211)
  (at package-74 city-loc-97)
  (at package-75 city-loc-266)
  (at package-76 city-loc-140)
  (at package-77 city-loc-108)
  (at package-78 city-loc-99)
  (at package-79 city-loc-79)
  (at package-80 city-loc-311)
  (at package-81 city-loc-242)
  (at package-82 city-loc-285)
  (at package-83 city-loc-297)
  (at package-84 city-loc-233)
  (at package-85 city-loc-79)
  (at package-86 city-loc-234)
  (at package-87 city-loc-164)
  (at package-88 city-loc-312)
  (at package-89 city-loc-181)
  (at package-90 city-loc-115)
  (at package-91 city-loc-192)
  (at package-92 city-loc-118)
  (at package-93 city-loc-168)
  (at package-94 city-loc-203)
  (at package-95 city-loc-259)
  (at package-96 city-loc-283)
  (at package-97 city-loc-299)
  (at package-98 city-loc-249)
  (at package-99 city-loc-205)
  (at package-100 city-loc-79)
  (at package-101 city-loc-80)
  (at package-102 city-loc-246)
  (at package-103 city-loc-279)
  (at package-104 city-loc-32)
  (at package-105 city-loc-310)
  (at package-106 city-loc-216)
  (at package-107 city-loc-311)
  (at package-108 city-loc-145)
  (at package-109 city-loc-8)
  (at package-110 city-loc-229)
  (at package-111 city-loc-60)
  (at package-112 city-loc-33)
  (at package-113 city-loc-28)
  (at package-114 city-loc-288)
  (at package-115 city-loc-247)
  (at package-116 city-loc-109)
  (at package-117 city-loc-77)
  (at package-118 city-loc-163)
  (at package-119 city-loc-92)
  (at package-120 city-loc-241)
  (at package-121 city-loc-47)
  (at package-122 city-loc-208)
  (at package-123 city-loc-149)
  (at package-124 city-loc-292)
  (at package-125 city-loc-274)
  (at package-126 city-loc-191)
  (at package-127 city-loc-195)
  (at package-128 city-loc-268)
  (at package-129 city-loc-232)
  (at package-130 city-loc-285)
  (at package-131 city-loc-38)
  (at package-132 city-loc-283)
  (at package-133 city-loc-97)
  (at package-134 city-loc-160)
  (at package-135 city-loc-189)
  (at package-136 city-loc-135)
  (at package-137 city-loc-223)
  (at package-138 city-loc-58)
  (at package-139 city-loc-278)
  (at package-140 city-loc-142)
  (at package-141 city-loc-109)
  (at package-142 city-loc-184)
  (at package-143 city-loc-84)
  (at package-144 city-loc-250)
  (at package-145 city-loc-211)
  (at package-146 city-loc-170)
  (at package-147 city-loc-99)
  (at package-148 city-loc-16)
  (at package-149 city-loc-271)
  (at package-150 city-loc-35)
  (at package-151 city-loc-312)
  (at package-152 city-loc-249)
  (at package-153 city-loc-292)
  (at package-154 city-loc-112)
  (at package-155 city-loc-134)
  (at package-156 city-loc-307)
  (at package-157 city-loc-28)
  (at package-158 city-loc-37)
  (at package-159 city-loc-160)
  (at package-160 city-loc-268)
  (at package-161 city-loc-240)
  (at package-162 city-loc-296)
  (at package-163 city-loc-99)
  (at package-164 city-loc-167)
  (at package-165 city-loc-101)
  (at package-166 city-loc-70)
  (at package-167 city-loc-139)
  (at package-168 city-loc-247)
  (at package-169 city-loc-75)
  (at package-170 city-loc-222)
  (at package-171 city-loc-60)
  (at package-172 city-loc-165)
  (at package-173 city-loc-130)
  (at package-174 city-loc-321)
  (at package-175 city-loc-191)
  (at package-176 city-loc-161)
  (at package-177 city-loc-77)
  (at package-178 city-loc-18)
  (at package-179 city-loc-131)
  (at package-180 city-loc-8)
  (at package-181 city-loc-113)
  (at package-182 city-loc-109)
  (at package-183 city-loc-246)
  (at package-184 city-loc-138)
  (at package-185 city-loc-85)
  (at package-186 city-loc-239)
  (at package-187 city-loc-21)
  (at package-188 city-loc-117)
  (at package-189 city-loc-210)
  (at package-190 city-loc-257)
  (at package-191 city-loc-96)
  (at package-192 city-loc-320)
  (at package-193 city-loc-105)
  (at package-194 city-loc-183)
  (at package-195 city-loc-283)
  (at package-196 city-loc-180)
  (at package-197 city-loc-201)
  (at package-198 city-loc-96)
  (at package-199 city-loc-146)
  (at package-200 city-loc-221)
  (at package-201 city-loc-80)
  (at package-202 city-loc-21)
  (at package-203 city-loc-62)
  (at package-204 city-loc-169)
  (at package-205 city-loc-290)
  (at package-206 city-loc-52)
  (at package-207 city-loc-217)
  (at package-208 city-loc-204)
  (at package-209 city-loc-315)
  (at package-210 city-loc-201)
  (at package-211 city-loc-54)
  (at package-212 city-loc-103)
  (at package-213 city-loc-136)
  (at package-214 city-loc-281)
  (at package-215 city-loc-227)
  (at package-216 city-loc-96)
  (at package-217 city-loc-87)
  (at package-218 city-loc-198)
  (at package-219 city-loc-269)
  (at package-220 city-loc-84)
  (at package-221 city-loc-83)
  (at package-222 city-loc-110)
  (at package-223 city-loc-59)
  (at package-224 city-loc-147)
  (at package-225 city-loc-257)
  (at package-226 city-loc-54)
  (at package-227 city-loc-273)
  (at package-228 city-loc-201)
  (at package-229 city-loc-204)
  (at package-230 city-loc-204)
  (at package-231 city-loc-290)
  (at package-232 city-loc-20)
  (at package-233 city-loc-131)
  (at package-234 city-loc-150)
  (at package-235 city-loc-166)
  (at package-236 city-loc-50)
  (at package-237 city-loc-290)
  (at package-238 city-loc-280)
  (at package-239 city-loc-231)
  (at package-240 city-loc-182)
  (at package-241 city-loc-120)
  (at package-242 city-loc-302)
  (at package-243 city-loc-99)
  (at package-244 city-loc-225)
  (at package-245 city-loc-137)
  (at package-246 city-loc-92)
  (at package-247 city-loc-314)
  (at package-248 city-loc-319)
  (at package-249 city-loc-75)
  (at package-250 city-loc-176)
  (at package-251 city-loc-276)
  (at package-252 city-loc-117)
  (at package-253 city-loc-317)
  (at package-254 city-loc-184)
  (at package-255 city-loc-80)
  (at package-256 city-loc-84)
  (at package-257 city-loc-319)
  (at package-258 city-loc-147)
  (at package-259 city-loc-235)
  (at package-260 city-loc-224)
  (at package-261 city-loc-182)
  (at package-262 city-loc-228)
  (at package-263 city-loc-206)
  (at package-264 city-loc-133)
  (at package-265 city-loc-136)
  (at package-266 city-loc-74)
  (at package-267 city-loc-188)
  (at package-268 city-loc-260)
  (at package-269 city-loc-226)
  (at package-270 city-loc-201)
  (at package-271 city-loc-41)
  (at package-272 city-loc-119)
  (at package-273 city-loc-300)
  (at package-274 city-loc-46)
  (at package-275 city-loc-54)
  (at package-276 city-loc-277)
  (at package-277 city-loc-180)
  (at package-278 city-loc-284)
  (at package-279 city-loc-74)
  (at package-280 city-loc-183)
  (at package-281 city-loc-72)
  (at package-282 city-loc-184)
  (at package-283 city-loc-284)
  (at package-284 city-loc-218)
  (at package-285 city-loc-196)
  (at package-286 city-loc-158)
  (at package-287 city-loc-98)
  (at package-288 city-loc-247)
  (at package-289 city-loc-20)
  (at package-290 city-loc-17)
  (at package-291 city-loc-33)
  (at package-292 city-loc-241)
  (at package-293 city-loc-115)
  (at package-294 city-loc-97)
  (at package-295 city-loc-275)
  (at package-296 city-loc-310)
  (at package-297 city-loc-131)
  (at package-298 city-loc-271)
  (at package-299 city-loc-292)
  (at package-300 city-loc-265)
  (at package-301 city-loc-65)
  (at package-302 city-loc-95)
  (at package-303 city-loc-226)
  (at package-304 city-loc-116)
  (at package-305 city-loc-10)
  (at package-306 city-loc-300)
  (at package-307 city-loc-30)
  (at package-308 city-loc-41)
  (at package-309 city-loc-123)
  (at package-310 city-loc-8)
  (at package-311 city-loc-93)
  (at package-312 city-loc-33)
  (at package-313 city-loc-122)
  (at package-314 city-loc-1)
  (at package-315 city-loc-67)
  (at package-316 city-loc-206)
  (at package-317 city-loc-136)
  (at package-318 city-loc-196)
  (at package-319 city-loc-124)
  (at package-320 city-loc-36)
  (at package-321 city-loc-141)
 ))
 (:metric minimize (total-cost))
)
