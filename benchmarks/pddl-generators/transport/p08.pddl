; Transport city-sequential-375nodes-1000size-3degree-100mindistance-20trucks-375packages-8seed

(define (problem transport-city-sequential-375nodes-1000size-3degree-100mindistance-20trucks-375packages-8seed)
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
  city-loc-322 - location
  city-loc-323 - location
  city-loc-324 - location
  city-loc-325 - location
  city-loc-326 - location
  city-loc-327 - location
  city-loc-328 - location
  city-loc-329 - location
  city-loc-330 - location
  city-loc-331 - location
  city-loc-332 - location
  city-loc-333 - location
  city-loc-334 - location
  city-loc-335 - location
  city-loc-336 - location
  city-loc-337 - location
  city-loc-338 - location
  city-loc-339 - location
  city-loc-340 - location
  city-loc-341 - location
  city-loc-342 - location
  city-loc-343 - location
  city-loc-344 - location
  city-loc-345 - location
  city-loc-346 - location
  city-loc-347 - location
  city-loc-348 - location
  city-loc-349 - location
  city-loc-350 - location
  city-loc-351 - location
  city-loc-352 - location
  city-loc-353 - location
  city-loc-354 - location
  city-loc-355 - location
  city-loc-356 - location
  city-loc-357 - location
  city-loc-358 - location
  city-loc-359 - location
  city-loc-360 - location
  city-loc-361 - location
  city-loc-362 - location
  city-loc-363 - location
  city-loc-364 - location
  city-loc-365 - location
  city-loc-366 - location
  city-loc-367 - location
  city-loc-368 - location
  city-loc-369 - location
  city-loc-370 - location
  city-loc-371 - location
  city-loc-372 - location
  city-loc-373 - location
  city-loc-374 - location
  city-loc-375 - location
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
  truck-19 - vehicle
  truck-20 - vehicle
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
  package-322 - package
  package-323 - package
  package-324 - package
  package-325 - package
  package-326 - package
  package-327 - package
  package-328 - package
  package-329 - package
  package-330 - package
  package-331 - package
  package-332 - package
  package-333 - package
  package-334 - package
  package-335 - package
  package-336 - package
  package-337 - package
  package-338 - package
  package-339 - package
  package-340 - package
  package-341 - package
  package-342 - package
  package-343 - package
  package-344 - package
  package-345 - package
  package-346 - package
  package-347 - package
  package-348 - package
  package-349 - package
  package-350 - package
  package-351 - package
  package-352 - package
  package-353 - package
  package-354 - package
  package-355 - package
  package-356 - package
  package-357 - package
  package-358 - package
  package-359 - package
  package-360 - package
  package-361 - package
  package-362 - package
  package-363 - package
  package-364 - package
  package-365 - package
  package-366 - package
  package-367 - package
  package-368 - package
  package-369 - package
  package-370 - package
  package-371 - package
  package-372 - package
  package-373 - package
  package-374 - package
  package-375 - package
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
  ; 2224,2069 -> 2123,2146
  (road city-loc-9 city-loc-7)
  (= (road-length city-loc-9 city-loc-7) 13)
  ; 2123,2146 -> 2224,2069
  (road city-loc-7 city-loc-9)
  (= (road-length city-loc-7 city-loc-9) 13)
  ; 2602,480 -> 2665,605
  (road city-loc-13 city-loc-3)
  (= (road-length city-loc-13 city-loc-3) 14)
  ; 2665,605 -> 2602,480
  (road city-loc-3 city-loc-13)
  (= (road-length city-loc-3 city-loc-13) 14)
  ; 366,1870 -> 201,1973
  (road city-loc-26 city-loc-15)
  (= (road-length city-loc-26 city-loc-15) 20)
  ; 201,1973 -> 366,1870
  (road city-loc-15 city-loc-26)
  (= (road-length city-loc-15 city-loc-26) 20)
  ; 366,1870 -> 314,1670
  (road city-loc-26 city-loc-19)
  (= (road-length city-loc-26 city-loc-19) 21)
  ; 314,1670 -> 366,1870
  (road city-loc-19 city-loc-26)
  (= (road-length city-loc-19 city-loc-26) 21)
  ; 2831,676 -> 2665,605
  (road city-loc-27 city-loc-3)
  (= (road-length city-loc-27 city-loc-3) 19)
  ; 2665,605 -> 2831,676
  (road city-loc-3 city-loc-27)
  (= (road-length city-loc-3 city-loc-27) 19)
  ; 3247,1360 -> 3326,1422
  (road city-loc-30 city-loc-16)
  (= (road-length city-loc-30 city-loc-16) 10)
  ; 3326,1422 -> 3247,1360
  (road city-loc-16 city-loc-30)
  (= (road-length city-loc-16 city-loc-30) 10)
  ; 2557,312 -> 2602,480
  (road city-loc-34 city-loc-13)
  (= (road-length city-loc-34 city-loc-13) 18)
  ; 2602,480 -> 2557,312
  (road city-loc-13 city-loc-34)
  (= (road-length city-loc-13 city-loc-34) 18)
  ; 629,3195 -> 731,3202
  (road city-loc-37 city-loc-17)
  (= (road-length city-loc-37 city-loc-17) 11)
  ; 731,3202 -> 629,3195
  (road city-loc-17 city-loc-37)
  (= (road-length city-loc-17 city-loc-37) 11)
  ; 3117,325 -> 3239,242
  (road city-loc-38 city-loc-35)
  (= (road-length city-loc-38 city-loc-35) 15)
  ; 3239,242 -> 3117,325
  (road city-loc-35 city-loc-38)
  (= (road-length city-loc-35 city-loc-38) 15)
  ; 2354,527 -> 2244,372
  (road city-loc-53 city-loc-50)
  (= (road-length city-loc-53 city-loc-50) 19)
  ; 2244,372 -> 2354,527
  (road city-loc-50 city-loc-53)
  (= (road-length city-loc-50 city-loc-53) 19)
  ; 3142,1128 -> 3299,1019
  (road city-loc-54 city-loc-12)
  (= (road-length city-loc-54 city-loc-12) 20)
  ; 3299,1019 -> 3142,1128
  (road city-loc-12 city-loc-54)
  (= (road-length city-loc-12 city-loc-54) 20)
  ; 3324,811 -> 3299,1019
  (road city-loc-59 city-loc-12)
  (= (road-length city-loc-59 city-loc-12) 21)
  ; 3299,1019 -> 3324,811
  (road city-loc-12 city-loc-59)
  (= (road-length city-loc-12 city-loc-59) 21)
  ; 3318,2013 -> 3294,1801
  (road city-loc-65 city-loc-64)
  (= (road-length city-loc-65 city-loc-64) 22)
  ; 3294,1801 -> 3318,2013
  (road city-loc-64 city-loc-65)
  (= (road-length city-loc-64 city-loc-65) 22)
  ; 756,3329 -> 731,3202
  (road city-loc-66 city-loc-17)
  (= (road-length city-loc-66 city-loc-17) 13)
  ; 731,3202 -> 756,3329
  (road city-loc-17 city-loc-66)
  (= (road-length city-loc-17 city-loc-66) 13)
  ; 756,3329 -> 629,3195
  (road city-loc-66 city-loc-37)
  (= (road-length city-loc-66 city-loc-37) 19)
  ; 629,3195 -> 756,3329
  (road city-loc-37 city-loc-66)
  (= (road-length city-loc-37 city-loc-66) 19)
  ; 3272,2233 -> 3339,2343
  (road city-loc-67 city-loc-58)
  (= (road-length city-loc-67 city-loc-58) 13)
  ; 3339,2343 -> 3272,2233
  (road city-loc-58 city-loc-67)
  (= (road-length city-loc-58 city-loc-67) 13)
  ; 907,305 -> 1040,379
  (road city-loc-71 city-loc-56)
  (= (road-length city-loc-71 city-loc-56) 16)
  ; 1040,379 -> 907,305
  (road city-loc-56 city-loc-71)
  (= (road-length city-loc-56 city-loc-71) 16)
  ; 3183,1855 -> 3294,1801
  (road city-loc-74 city-loc-64)
  (= (road-length city-loc-74 city-loc-64) 13)
  ; 3294,1801 -> 3183,1855
  (road city-loc-64 city-loc-74)
  (= (road-length city-loc-64 city-loc-74) 13)
  ; 3183,1855 -> 3318,2013
  (road city-loc-74 city-loc-65)
  (= (road-length city-loc-74 city-loc-65) 21)
  ; 3318,2013 -> 3183,1855
  (road city-loc-65 city-loc-74)
  (= (road-length city-loc-65 city-loc-74) 21)
  ; 1860,1403 -> 1749,1594
  (road city-loc-75 city-loc-47)
  (= (road-length city-loc-75 city-loc-47) 23)
  ; 1749,1594 -> 1860,1403
  (road city-loc-47 city-loc-75)
  (= (road-length city-loc-47 city-loc-75) 23)
  ; 1198,2223 -> 1107,2111
  (road city-loc-78 city-loc-2)
  (= (road-length city-loc-78 city-loc-2) 15)
  ; 1107,2111 -> 1198,2223
  (road city-loc-2 city-loc-78)
  (= (road-length city-loc-2 city-loc-78) 15)
  ; 3296,2572 -> 3178,2705
  (road city-loc-79 city-loc-39)
  (= (road-length city-loc-79 city-loc-39) 18)
  ; 3178,2705 -> 3296,2572
  (road city-loc-39 city-loc-79)
  (= (road-length city-loc-39 city-loc-79) 18)
  ; 1573,966 -> 1646,1076
  (road city-loc-80 city-loc-40)
  (= (road-length city-loc-80 city-loc-40) 14)
  ; 1646,1076 -> 1573,966
  (road city-loc-40 city-loc-80)
  (= (road-length city-loc-40 city-loc-80) 14)
  ; 1661,2395 -> 1530,2323
  (road city-loc-81 city-loc-21)
  (= (road-length city-loc-81 city-loc-21) 15)
  ; 1530,2323 -> 1661,2395
  (road city-loc-21 city-loc-81)
  (= (road-length city-loc-21 city-loc-81) 15)
  ; 1661,2395 -> 1516,2564
  (road city-loc-81 city-loc-63)
  (= (road-length city-loc-81 city-loc-63) 23)
  ; 1516,2564 -> 1661,2395
  (road city-loc-63 city-loc-81)
  (= (road-length city-loc-63 city-loc-81) 23)
  ; 204,1713 -> 314,1670
  (road city-loc-83 city-loc-19)
  (= (road-length city-loc-83 city-loc-19) 12)
  ; 314,1670 -> 204,1713
  (road city-loc-19 city-loc-83)
  (= (road-length city-loc-19 city-loc-83) 12)
  ; 591,2996 -> 629,3195
  (road city-loc-86 city-loc-37)
  (= (road-length city-loc-86 city-loc-37) 21)
  ; 629,3195 -> 591,2996
  (road city-loc-37 city-loc-86)
  (= (road-length city-loc-37 city-loc-86) 21)
  ; 3106,2356 -> 3272,2233
  (road city-loc-87 city-loc-67)
  (= (road-length city-loc-87 city-loc-67) 21)
  ; 3272,2233 -> 3106,2356
  (road city-loc-67 city-loc-87)
  (= (road-length city-loc-67 city-loc-87) 21)
  ; 125,964 -> 229,910
  (road city-loc-89 city-loc-22)
  (= (road-length city-loc-89 city-loc-22) 12)
  ; 229,910 -> 125,964
  (road city-loc-22 city-loc-89)
  (= (road-length city-loc-22 city-loc-89) 12)
  ; 370,2588 -> 314,2753
  (road city-loc-92 city-loc-48)
  (= (road-length city-loc-92 city-loc-48) 18)
  ; 314,2753 -> 370,2588
  (road city-loc-48 city-loc-92)
  (= (road-length city-loc-48 city-loc-92) 18)
  ; 439,998 -> 387,1131
  (road city-loc-93 city-loc-49)
  (= (road-length city-loc-93 city-loc-49) 15)
  ; 387,1131 -> 439,998
  (road city-loc-49 city-loc-93)
  (= (road-length city-loc-49 city-loc-93) 15)
  ; 2461,1045 -> 2410,833
  (road city-loc-94 city-loc-11)
  (= (road-length city-loc-94 city-loc-11) 22)
  ; 2410,833 -> 2461,1045
  (road city-loc-11 city-loc-94)
  (= (road-length city-loc-11 city-loc-94) 22)
  ; 2461,1045 -> 2328,1204
  (road city-loc-94 city-loc-31)
  (= (road-length city-loc-94 city-loc-31) 21)
  ; 2328,1204 -> 2461,1045
  (road city-loc-31 city-loc-94)
  (= (road-length city-loc-31 city-loc-94) 21)
  ; 2766,16 -> 2711,128
  (road city-loc-95 city-loc-36)
  (= (road-length city-loc-95 city-loc-36) 13)
  ; 2711,128 -> 2766,16
  (road city-loc-36 city-loc-95)
  (= (road-length city-loc-36 city-loc-95) 13)
  ; 2948,1159 -> 3142,1128
  (road city-loc-98 city-loc-54)
  (= (road-length city-loc-98 city-loc-54) 20)
  ; 3142,1128 -> 2948,1159
  (road city-loc-54 city-loc-98)
  (= (road-length city-loc-54 city-loc-98) 20)
  ; 2948,1159 -> 2880,975
  (road city-loc-98 city-loc-55)
  (= (road-length city-loc-98 city-loc-55) 20)
  ; 2880,975 -> 2948,1159
  (road city-loc-55 city-loc-98)
  (= (road-length city-loc-55 city-loc-98) 20)
  ; 483,218 -> 387,47
  (road city-loc-99 city-loc-1)
  (= (road-length city-loc-99 city-loc-1) 20)
  ; 387,47 -> 483,218
  (road city-loc-1 city-loc-99)
  (= (road-length city-loc-1 city-loc-99) 20)
  ; 312,3114 -> 113,3053
  (road city-loc-100 city-loc-96)
  (= (road-length city-loc-100 city-loc-96) 21)
  ; 113,3053 -> 312,3114
  (road city-loc-96 city-loc-100)
  (= (road-length city-loc-96 city-loc-100) 21)
  ; 1789,2658 -> 1868,2846
  (road city-loc-101 city-loc-46)
  (= (road-length city-loc-101 city-loc-46) 21)
  ; 1868,2846 -> 1789,2658
  (road city-loc-46 city-loc-101)
  (= (road-length city-loc-46 city-loc-101) 21)
  ; 2745,1832 -> 2771,2019
  (road city-loc-102 city-loc-44)
  (= (road-length city-loc-102 city-loc-44) 19)
  ; 2771,2019 -> 2745,1832
  (road city-loc-44 city-loc-102)
  (= (road-length city-loc-44 city-loc-102) 19)
  ; 1349,1405 -> 1448,1261
  (road city-loc-104 city-loc-42)
  (= (road-length city-loc-104 city-loc-42) 18)
  ; 1448,1261 -> 1349,1405
  (road city-loc-42 city-loc-104)
  (= (road-length city-loc-42 city-loc-104) 18)
  ; 1936,2729 -> 1868,2846
  (road city-loc-105 city-loc-46)
  (= (road-length city-loc-105 city-loc-46) 14)
  ; 1868,2846 -> 1936,2729
  (road city-loc-46 city-loc-105)
  (= (road-length city-loc-46 city-loc-105) 14)
  ; 1936,2729 -> 1789,2658
  (road city-loc-105 city-loc-101)
  (= (road-length city-loc-105 city-loc-101) 17)
  ; 1789,2658 -> 1936,2729
  (road city-loc-101 city-loc-105)
  (= (road-length city-loc-101 city-loc-105) 17)
  ; 872,501 -> 1040,379
  (road city-loc-106 city-loc-56)
  (= (road-length city-loc-106 city-loc-56) 21)
  ; 1040,379 -> 872,501
  (road city-loc-56 city-loc-106)
  (= (road-length city-loc-56 city-loc-106) 21)
  ; 872,501 -> 907,305
  (road city-loc-106 city-loc-71)
  (= (road-length city-loc-106 city-loc-71) 20)
  ; 907,305 -> 872,501
  (road city-loc-71 city-loc-106)
  (= (road-length city-loc-71 city-loc-106) 20)
  ; 984,1745 -> 836,1591
  (road city-loc-107 city-loc-61)
  (= (road-length city-loc-107 city-loc-61) 22)
  ; 836,1591 -> 984,1745
  (road city-loc-61 city-loc-107)
  (= (road-length city-loc-61 city-loc-107) 22)
  ; 1656,2185 -> 1530,2323
  (road city-loc-109 city-loc-21)
  (= (road-length city-loc-109 city-loc-21) 19)
  ; 1530,2323 -> 1656,2185
  (road city-loc-21 city-loc-109)
  (= (road-length city-loc-21 city-loc-109) 19)
  ; 1656,2185 -> 1661,2395
  (road city-loc-109 city-loc-81)
  (= (road-length city-loc-109 city-loc-81) 21)
  ; 1661,2395 -> 1656,2185
  (road city-loc-81 city-loc-109)
  (= (road-length city-loc-81 city-loc-109) 21)
  ; 1885,735 -> 2026,851
  (road city-loc-110 city-loc-23)
  (= (road-length city-loc-110 city-loc-23) 19)
  ; 2026,851 -> 1885,735
  (road city-loc-23 city-loc-110)
  (= (road-length city-loc-23 city-loc-110) 19)
  ; 1885,735 -> 1746,657
  (road city-loc-110 city-loc-76)
  (= (road-length city-loc-110 city-loc-76) 16)
  ; 1746,657 -> 1885,735
  (road city-loc-76 city-loc-110)
  (= (road-length city-loc-76 city-loc-110) 16)
  ; 1495,3216 -> 1374,3353
  (road city-loc-111 city-loc-103)
  (= (road-length city-loc-111 city-loc-103) 19)
  ; 1374,3353 -> 1495,3216
  (road city-loc-103 city-loc-111)
  (= (road-length city-loc-103 city-loc-111) 19)
  ; 646,1489 -> 836,1591
  (road city-loc-113 city-loc-61)
  (= (road-length city-loc-113 city-loc-61) 22)
  ; 836,1591 -> 646,1489
  (road city-loc-61 city-loc-113)
  (= (road-length city-loc-61 city-loc-113) 22)
  ; 646,1489 -> 565,1399
  (road city-loc-113 city-loc-70)
  (= (road-length city-loc-113 city-loc-70) 13)
  ; 565,1399 -> 646,1489
  (road city-loc-70 city-loc-113)
  (= (road-length city-loc-70 city-loc-113) 13)
  ; 1555,3061 -> 1495,3216
  (road city-loc-115 city-loc-111)
  (= (road-length city-loc-115 city-loc-111) 17)
  ; 1495,3216 -> 1555,3061
  (road city-loc-111 city-loc-115)
  (= (road-length city-loc-111 city-loc-115) 17)
  ; 610,1094 -> 734,918
  (road city-loc-116 city-loc-33)
  (= (road-length city-loc-116 city-loc-33) 22)
  ; 734,918 -> 610,1094
  (road city-loc-33 city-loc-116)
  (= (road-length city-loc-33 city-loc-116) 22)
  ; 610,1094 -> 439,998
  (road city-loc-116 city-loc-93)
  (= (road-length city-loc-116 city-loc-93) 20)
  ; 439,998 -> 610,1094
  (road city-loc-93 city-loc-116)
  (= (road-length city-loc-93 city-loc-116) 20)
  ; 464,2808 -> 314,2753
  (road city-loc-117 city-loc-48)
  (= (road-length city-loc-117 city-loc-48) 16)
  ; 314,2753 -> 464,2808
  (road city-loc-48 city-loc-117)
  (= (road-length city-loc-48 city-loc-117) 16)
  ; 2821,261 -> 2711,128
  (road city-loc-118 city-loc-36)
  (= (road-length city-loc-118 city-loc-36) 18)
  ; 2711,128 -> 2821,261
  (road city-loc-36 city-loc-118)
  (= (road-length city-loc-36 city-loc-118) 18)
  ; 61,1833 -> 201,1973
  (road city-loc-119 city-loc-15)
  (= (road-length city-loc-119 city-loc-15) 20)
  ; 201,1973 -> 61,1833
  (road city-loc-15 city-loc-119)
  (= (road-length city-loc-15 city-loc-119) 20)
  ; 61,1833 -> 204,1713
  (road city-loc-119 city-loc-83)
  (= (road-length city-loc-119 city-loc-83) 19)
  ; 204,1713 -> 61,1833
  (road city-loc-83 city-loc-119)
  (= (road-length city-loc-83 city-loc-119) 19)
  ; 1000,1441 -> 836,1591
  (road city-loc-120 city-loc-61)
  (= (road-length city-loc-120 city-loc-61) 23)
  ; 836,1591 -> 1000,1441
  (road city-loc-61 city-loc-120)
  (= (road-length city-loc-61 city-loc-120) 23)
  ; 1373,3085 -> 1495,3216
  (road city-loc-121 city-loc-111)
  (= (road-length city-loc-121 city-loc-111) 18)
  ; 1495,3216 -> 1373,3085
  (road city-loc-111 city-loc-121)
  (= (road-length city-loc-111 city-loc-121) 18)
  ; 1373,3085 -> 1555,3061
  (road city-loc-121 city-loc-115)
  (= (road-length city-loc-121 city-loc-115) 19)
  ; 1555,3061 -> 1373,3085
  (road city-loc-115 city-loc-121)
  (= (road-length city-loc-115 city-loc-121) 19)
  ; 3168,2829 -> 3268,2991
  (road city-loc-122 city-loc-28)
  (= (road-length city-loc-122 city-loc-28) 19)
  ; 3268,2991 -> 3168,2829
  (road city-loc-28 city-loc-122)
  (= (road-length city-loc-28 city-loc-122) 19)
  ; 3168,2829 -> 3178,2705
  (road city-loc-122 city-loc-39)
  (= (road-length city-loc-122 city-loc-39) 13)
  ; 3178,2705 -> 3168,2829
  (road city-loc-39 city-loc-122)
  (= (road-length city-loc-39 city-loc-122) 13)
  ; 2005,3198 -> 1829,3251
  (road city-loc-123 city-loc-6)
  (= (road-length city-loc-123 city-loc-6) 19)
  ; 1829,3251 -> 2005,3198
  (road city-loc-6 city-loc-123)
  (= (road-length city-loc-6 city-loc-123) 19)
  ; 2005,3198 -> 1998,3065
  (road city-loc-123 city-loc-25)
  (= (road-length city-loc-123 city-loc-25) 14)
  ; 1998,3065 -> 2005,3198
  (road city-loc-25 city-loc-123)
  (= (road-length city-loc-25 city-loc-123) 14)
  ; 2005,3198 -> 2128,3371
  (road city-loc-123 city-loc-112)
  (= (road-length city-loc-123 city-loc-112) 22)
  ; 2128,3371 -> 2005,3198
  (road city-loc-112 city-loc-123)
  (= (road-length city-loc-112 city-loc-123) 22)
  ; 1193,303 -> 1040,379
  (road city-loc-124 city-loc-56)
  (= (road-length city-loc-124 city-loc-56) 18)
  ; 1040,379 -> 1193,303
  (road city-loc-56 city-loc-124)
  (= (road-length city-loc-56 city-loc-124) 18)
  ; 241,734 -> 129,635
  (road city-loc-125 city-loc-18)
  (= (road-length city-loc-125 city-loc-18) 15)
  ; 129,635 -> 241,734
  (road city-loc-18 city-loc-125)
  (= (road-length city-loc-18 city-loc-125) 15)
  ; 241,734 -> 229,910
  (road city-loc-125 city-loc-22)
  (= (road-length city-loc-125 city-loc-22) 18)
  ; 229,910 -> 241,734
  (road city-loc-22 city-loc-125)
  (= (road-length city-loc-22 city-loc-125) 18)
  ; 1010,3051 -> 1022,3158
  (road city-loc-126 city-loc-41)
  (= (road-length city-loc-126 city-loc-41) 11)
  ; 1022,3158 -> 1010,3051
  (road city-loc-41 city-loc-126)
  (= (road-length city-loc-41 city-loc-126) 11)
  ; 1010,3051 -> 1165,2972
  (road city-loc-126 city-loc-62)
  (= (road-length city-loc-126 city-loc-62) 18)
  ; 1165,2972 -> 1010,3051
  (road city-loc-62 city-loc-126)
  (= (road-length city-loc-62 city-loc-126) 18)
  ; 96,1101 -> 63,1219
  (road city-loc-127 city-loc-60)
  (= (road-length city-loc-127 city-loc-60) 13)
  ; 63,1219 -> 96,1101
  (road city-loc-60 city-loc-127)
  (= (road-length city-loc-60 city-loc-127) 13)
  ; 96,1101 -> 125,964
  (road city-loc-127 city-loc-89)
  (= (road-length city-loc-127 city-loc-89) 14)
  ; 125,964 -> 96,1101
  (road city-loc-89 city-loc-127)
  (= (road-length city-loc-89 city-loc-127) 14)
  ; 1299,1224 -> 1448,1261
  (road city-loc-128 city-loc-42)
  (= (road-length city-loc-128 city-loc-42) 16)
  ; 1448,1261 -> 1299,1224
  (road city-loc-42 city-loc-128)
  (= (road-length city-loc-42 city-loc-128) 16)
  ; 1299,1224 -> 1349,1405
  (road city-loc-128 city-loc-104)
  (= (road-length city-loc-128 city-loc-104) 19)
  ; 1349,1405 -> 1299,1224
  (road city-loc-104 city-loc-128)
  (= (road-length city-loc-104 city-loc-128) 19)
  ; 468,2518 -> 370,2588
  (road city-loc-129 city-loc-92)
  (= (road-length city-loc-129 city-loc-92) 12)
  ; 370,2588 -> 468,2518
  (road city-loc-92 city-loc-129)
  (= (road-length city-loc-92 city-loc-129) 12)
  ; 1644,1701 -> 1749,1594
  (road city-loc-130 city-loc-47)
  (= (road-length city-loc-130 city-loc-47) 15)
  ; 1749,1594 -> 1644,1701
  (road city-loc-47 city-loc-130)
  (= (road-length city-loc-47 city-loc-130) 15)
  ; 1644,1701 -> 1752,1853
  (road city-loc-130 city-loc-82)
  (= (road-length city-loc-130 city-loc-82) 19)
  ; 1752,1853 -> 1644,1701
  (road city-loc-82 city-loc-130)
  (= (road-length city-loc-82 city-loc-130) 19)
  ; 2506,602 -> 2665,605
  (road city-loc-131 city-loc-3)
  (= (road-length city-loc-131 city-loc-3) 16)
  ; 2665,605 -> 2506,602
  (road city-loc-3 city-loc-131)
  (= (road-length city-loc-3 city-loc-131) 16)
  ; 2506,602 -> 2602,480
  (road city-loc-131 city-loc-13)
  (= (road-length city-loc-131 city-loc-13) 16)
  ; 2602,480 -> 2506,602
  (road city-loc-13 city-loc-131)
  (= (road-length city-loc-13 city-loc-131) 16)
  ; 2506,602 -> 2354,527
  (road city-loc-131 city-loc-53)
  (= (road-length city-loc-131 city-loc-53) 17)
  ; 2354,527 -> 2506,602
  (road city-loc-53 city-loc-131)
  (= (road-length city-loc-53 city-loc-131) 17)
  ; 1153,3077 -> 1022,3158
  (road city-loc-132 city-loc-41)
  (= (road-length city-loc-132 city-loc-41) 16)
  ; 1022,3158 -> 1153,3077
  (road city-loc-41 city-loc-132)
  (= (road-length city-loc-41 city-loc-132) 16)
  ; 1153,3077 -> 1165,2972
  (road city-loc-132 city-loc-62)
  (= (road-length city-loc-132 city-loc-62) 11)
  ; 1165,2972 -> 1153,3077
  (road city-loc-62 city-loc-132)
  (= (road-length city-loc-62 city-loc-132) 11)
  ; 1153,3077 -> 1373,3085
  (road city-loc-132 city-loc-121)
  (= (road-length city-loc-132 city-loc-121) 22)
  ; 1373,3085 -> 1153,3077
  (road city-loc-121 city-loc-132)
  (= (road-length city-loc-121 city-loc-132) 22)
  ; 1153,3077 -> 1010,3051
  (road city-loc-132 city-loc-126)
  (= (road-length city-loc-132 city-loc-126) 15)
  ; 1010,3051 -> 1153,3077
  (road city-loc-126 city-loc-132)
  (= (road-length city-loc-126 city-loc-132) 15)
  ; 1731,115 -> 1640,241
  (road city-loc-133 city-loc-77)
  (= (road-length city-loc-133 city-loc-77) 16)
  ; 1640,241 -> 1731,115
  (road city-loc-77 city-loc-133)
  (= (road-length city-loc-77 city-loc-133) 16)
  ; 2117,1045 -> 2026,851
  (road city-loc-135 city-loc-23)
  (= (road-length city-loc-135 city-loc-23) 22)
  ; 2026,851 -> 2117,1045
  (road city-loc-23 city-loc-135)
  (= (road-length city-loc-23 city-loc-135) 22)
  ; 999,513 -> 1040,379
  (road city-loc-136 city-loc-56)
  (= (road-length city-loc-136 city-loc-56) 14)
  ; 1040,379 -> 999,513
  (road city-loc-56 city-loc-136)
  (= (road-length city-loc-56 city-loc-136) 14)
  ; 999,513 -> 872,501
  (road city-loc-136 city-loc-106)
  (= (road-length city-loc-136 city-loc-106) 13)
  ; 872,501 -> 999,513
  (road city-loc-106 city-loc-136)
  (= (road-length city-loc-106 city-loc-136) 13)
  ; 315,832 -> 229,910
  (road city-loc-137 city-loc-22)
  (= (road-length city-loc-137 city-loc-22) 12)
  ; 229,910 -> 315,832
  (road city-loc-22 city-loc-137)
  (= (road-length city-loc-22 city-loc-137) 12)
  ; 315,832 -> 439,998
  (road city-loc-137 city-loc-93)
  (= (road-length city-loc-137 city-loc-93) 21)
  ; 439,998 -> 315,832
  (road city-loc-93 city-loc-137)
  (= (road-length city-loc-93 city-loc-137) 21)
  ; 315,832 -> 241,734
  (road city-loc-137 city-loc-125)
  (= (road-length city-loc-137 city-loc-125) 13)
  ; 241,734 -> 315,832
  (road city-loc-125 city-loc-137)
  (= (road-length city-loc-125 city-loc-137) 13)
  ; 542,2651 -> 370,2588
  (road city-loc-138 city-loc-92)
  (= (road-length city-loc-138 city-loc-92) 19)
  ; 370,2588 -> 542,2651
  (road city-loc-92 city-loc-138)
  (= (road-length city-loc-92 city-loc-138) 19)
  ; 542,2651 -> 464,2808
  (road city-loc-138 city-loc-117)
  (= (road-length city-loc-138 city-loc-117) 18)
  ; 464,2808 -> 542,2651
  (road city-loc-117 city-loc-138)
  (= (road-length city-loc-117 city-loc-138) 18)
  ; 542,2651 -> 468,2518
  (road city-loc-138 city-loc-129)
  (= (road-length city-loc-138 city-loc-129) 16)
  ; 468,2518 -> 542,2651
  (road city-loc-129 city-loc-138)
  (= (road-length city-loc-129 city-loc-138) 16)
  ; 1068,3277 -> 1022,3158
  (road city-loc-139 city-loc-41)
  (= (road-length city-loc-139 city-loc-41) 13)
  ; 1022,3158 -> 1068,3277
  (road city-loc-41 city-loc-139)
  (= (road-length city-loc-41 city-loc-139) 13)
  ; 1068,3277 -> 1153,3077
  (road city-loc-139 city-loc-132)
  (= (road-length city-loc-139 city-loc-132) 22)
  ; 1153,3077 -> 1068,3277
  (road city-loc-132 city-loc-139)
  (= (road-length city-loc-132 city-loc-139) 22)
  ; 2048,2624 -> 2149,2466
  (road city-loc-142 city-loc-4)
  (= (road-length city-loc-142 city-loc-4) 19)
  ; 2149,2466 -> 2048,2624
  (road city-loc-4 city-loc-142)
  (= (road-length city-loc-4 city-loc-142) 19)
  ; 2048,2624 -> 2167,2700
  (road city-loc-142 city-loc-43)
  (= (road-length city-loc-142 city-loc-43) 15)
  ; 2167,2700 -> 2048,2624
  (road city-loc-43 city-loc-142)
  (= (road-length city-loc-43 city-loc-142) 15)
  ; 2048,2624 -> 1936,2729
  (road city-loc-142 city-loc-105)
  (= (road-length city-loc-142 city-loc-105) 16)
  ; 1936,2729 -> 2048,2624
  (road city-loc-105 city-loc-142)
  (= (road-length city-loc-105 city-loc-142) 16)
  ; 1390,780 -> 1259,692
  (road city-loc-143 city-loc-68)
  (= (road-length city-loc-143 city-loc-68) 16)
  ; 1259,692 -> 1390,780
  (road city-loc-68 city-loc-143)
  (= (road-length city-loc-68 city-loc-143) 16)
  ; 1552,1930 -> 1752,1853
  (road city-loc-144 city-loc-82)
  (= (road-length city-loc-144 city-loc-82) 22)
  ; 1752,1853 -> 1552,1930
  (road city-loc-82 city-loc-144)
  (= (road-length city-loc-82 city-loc-144) 22)
  ; 2982,367 -> 3117,325
  (road city-loc-145 city-loc-38)
  (= (road-length city-loc-145 city-loc-38) 15)
  ; 3117,325 -> 2982,367
  (road city-loc-38 city-loc-145)
  (= (road-length city-loc-38 city-loc-145) 15)
  ; 2982,367 -> 2821,261
  (road city-loc-145 city-loc-118)
  (= (road-length city-loc-145 city-loc-118) 20)
  ; 2821,261 -> 2982,367
  (road city-loc-118 city-loc-145)
  (= (road-length city-loc-118 city-loc-145) 20)
  ; 2428,2938 -> 2576,3090
  (road city-loc-146 city-loc-73)
  (= (road-length city-loc-146 city-loc-73) 22)
  ; 2576,3090 -> 2428,2938
  (road city-loc-73 city-loc-146)
  (= (road-length city-loc-73 city-loc-146) 22)
  ; 2428,2938 -> 2215,2963
  (road city-loc-146 city-loc-88)
  (= (road-length city-loc-146 city-loc-88) 22)
  ; 2215,2963 -> 2428,2938
  (road city-loc-88 city-loc-146)
  (= (road-length city-loc-88 city-loc-146) 22)
  ; 3138,1349 -> 3326,1422
  (road city-loc-147 city-loc-16)
  (= (road-length city-loc-147 city-loc-16) 21)
  ; 3326,1422 -> 3138,1349
  (road city-loc-16 city-loc-147)
  (= (road-length city-loc-16 city-loc-147) 21)
  ; 3138,1349 -> 3247,1360
  (road city-loc-147 city-loc-30)
  (= (road-length city-loc-147 city-loc-30) 11)
  ; 3247,1360 -> 3138,1349
  (road city-loc-30 city-loc-147)
  (= (road-length city-loc-30 city-loc-147) 11)
  ; 3138,1349 -> 3142,1128
  (road city-loc-147 city-loc-54)
  (= (road-length city-loc-147 city-loc-54) 23)
  ; 3142,1128 -> 3138,1349
  (road city-loc-54 city-loc-147)
  (= (road-length city-loc-54 city-loc-147) 23)
  ; 1127,1228 -> 1299,1224
  (road city-loc-148 city-loc-128)
  (= (road-length city-loc-148 city-loc-128) 18)
  ; 1299,1224 -> 1127,1228
  (road city-loc-128 city-loc-148)
  (= (road-length city-loc-128 city-loc-148) 18)
  ; 2984,1456 -> 2886,1397
  (road city-loc-149 city-loc-24)
  (= (road-length city-loc-149 city-loc-24) 12)
  ; 2886,1397 -> 2984,1456
  (road city-loc-24 city-loc-149)
  (= (road-length city-loc-24 city-loc-149) 12)
  ; 2984,1456 -> 3138,1349
  (road city-loc-149 city-loc-147)
  (= (road-length city-loc-149 city-loc-147) 19)
  ; 3138,1349 -> 2984,1456
  (road city-loc-147 city-loc-149)
  (= (road-length city-loc-147 city-loc-149) 19)
  ; 3373,2161 -> 3339,2343
  (road city-loc-150 city-loc-58)
  (= (road-length city-loc-150 city-loc-58) 19)
  ; 3339,2343 -> 3373,2161
  (road city-loc-58 city-loc-150)
  (= (road-length city-loc-58 city-loc-150) 19)
  ; 3373,2161 -> 3318,2013
  (road city-loc-150 city-loc-65)
  (= (road-length city-loc-150 city-loc-65) 16)
  ; 3318,2013 -> 3373,2161
  (road city-loc-65 city-loc-150)
  (= (road-length city-loc-65 city-loc-150) 16)
  ; 3373,2161 -> 3272,2233
  (road city-loc-150 city-loc-67)
  (= (road-length city-loc-150 city-loc-67) 13)
  ; 3272,2233 -> 3373,2161
  (road city-loc-67 city-loc-150)
  (= (road-length city-loc-67 city-loc-150) 13)
  ; 1377,1880 -> 1306,1756
  (road city-loc-151 city-loc-90)
  (= (road-length city-loc-151 city-loc-90) 15)
  ; 1306,1756 -> 1377,1880
  (road city-loc-90 city-loc-151)
  (= (road-length city-loc-90 city-loc-151) 15)
  ; 1377,1880 -> 1552,1930
  (road city-loc-151 city-loc-144)
  (= (road-length city-loc-151 city-loc-144) 19)
  ; 1552,1930 -> 1377,1880
  (road city-loc-144 city-loc-151)
  (= (road-length city-loc-144 city-loc-151) 19)
  ; 1707,908 -> 1646,1076
  (road city-loc-153 city-loc-40)
  (= (road-length city-loc-153 city-loc-40) 18)
  ; 1646,1076 -> 1707,908
  (road city-loc-40 city-loc-153)
  (= (road-length city-loc-40 city-loc-153) 18)
  ; 1707,908 -> 1573,966
  (road city-loc-153 city-loc-80)
  (= (road-length city-loc-153 city-loc-80) 15)
  ; 1573,966 -> 1707,908
  (road city-loc-80 city-loc-153)
  (= (road-length city-loc-80 city-loc-153) 15)
  ; 2231,1948 -> 2224,2069
  (road city-loc-154 city-loc-9)
  (= (road-length city-loc-154 city-loc-9) 13)
  ; 2224,2069 -> 2231,1948
  (road city-loc-9 city-loc-154)
  (= (road-length city-loc-9 city-loc-154) 13)
  ; 3360,2827 -> 3268,2991
  (road city-loc-156 city-loc-28)
  (= (road-length city-loc-156 city-loc-28) 19)
  ; 3268,2991 -> 3360,2827
  (road city-loc-28 city-loc-156)
  (= (road-length city-loc-28 city-loc-156) 19)
  ; 3360,2827 -> 3178,2705
  (road city-loc-156 city-loc-39)
  (= (road-length city-loc-156 city-loc-39) 22)
  ; 3178,2705 -> 3360,2827
  (road city-loc-39 city-loc-156)
  (= (road-length city-loc-39 city-loc-156) 22)
  ; 3360,2827 -> 3168,2829
  (road city-loc-156 city-loc-122)
  (= (road-length city-loc-156 city-loc-122) 20)
  ; 3168,2829 -> 3360,2827
  (road city-loc-122 city-loc-156)
  (= (road-length city-loc-122 city-loc-156) 20)
  ; 640,770 -> 734,918
  (road city-loc-157 city-loc-33)
  (= (road-length city-loc-157 city-loc-33) 18)
  ; 734,918 -> 640,770
  (road city-loc-33 city-loc-157)
  (= (road-length city-loc-33 city-loc-157) 18)
  ; 2931,2466 -> 3106,2356
  (road city-loc-158 city-loc-87)
  (= (road-length city-loc-158 city-loc-87) 21)
  ; 3106,2356 -> 2931,2466
  (road city-loc-87 city-loc-158)
  (= (road-length city-loc-87 city-loc-158) 21)
  ; 626,2722 -> 464,2808
  (road city-loc-159 city-loc-117)
  (= (road-length city-loc-159 city-loc-117) 19)
  ; 464,2808 -> 626,2722
  (road city-loc-117 city-loc-159)
  (= (road-length city-loc-117 city-loc-159) 19)
  ; 626,2722 -> 542,2651
  (road city-loc-159 city-loc-138)
  (= (road-length city-loc-159 city-loc-138) 11)
  ; 542,2651 -> 626,2722
  (road city-loc-138 city-loc-159)
  (= (road-length city-loc-138 city-loc-159) 11)
  ; 1022,2915 -> 1165,2972
  (road city-loc-160 city-loc-62)
  (= (road-length city-loc-160 city-loc-62) 16)
  ; 1165,2972 -> 1022,2915
  (road city-loc-62 city-loc-160)
  (= (road-length city-loc-62 city-loc-160) 16)
  ; 1022,2915 -> 1010,3051
  (road city-loc-160 city-loc-126)
  (= (road-length city-loc-160 city-loc-126) 14)
  ; 1010,3051 -> 1022,2915
  (road city-loc-126 city-loc-160)
  (= (road-length city-loc-126 city-loc-160) 14)
  ; 1022,2915 -> 1153,3077
  (road city-loc-160 city-loc-132)
  (= (road-length city-loc-160 city-loc-132) 21)
  ; 1153,3077 -> 1022,2915
  (road city-loc-132 city-loc-160)
  (= (road-length city-loc-132 city-loc-160) 21)
  ; 1879,1753 -> 1749,1594
  (road city-loc-162 city-loc-47)
  (= (road-length city-loc-162 city-loc-47) 21)
  ; 1749,1594 -> 1879,1753
  (road city-loc-47 city-loc-162)
  (= (road-length city-loc-47 city-loc-162) 21)
  ; 1879,1753 -> 1752,1853
  (road city-loc-162 city-loc-82)
  (= (road-length city-loc-162 city-loc-82) 17)
  ; 1752,1853 -> 1879,1753
  (road city-loc-82 city-loc-162)
  (= (road-length city-loc-82 city-loc-162) 17)
  ; 1805,2487 -> 1907,2363
  (road city-loc-163 city-loc-51)
  (= (road-length city-loc-163 city-loc-51) 17)
  ; 1907,2363 -> 1805,2487
  (road city-loc-51 city-loc-163)
  (= (road-length city-loc-51 city-loc-163) 17)
  ; 1805,2487 -> 1661,2395
  (road city-loc-163 city-loc-81)
  (= (road-length city-loc-163 city-loc-81) 18)
  ; 1661,2395 -> 1805,2487
  (road city-loc-81 city-loc-163)
  (= (road-length city-loc-81 city-loc-163) 18)
  ; 1805,2487 -> 1789,2658
  (road city-loc-163 city-loc-101)
  (= (road-length city-loc-163 city-loc-101) 18)
  ; 1789,2658 -> 1805,2487
  (road city-loc-101 city-loc-163)
  (= (road-length city-loc-101 city-loc-163) 18)
  ; 2996,2794 -> 3178,2705
  (road city-loc-164 city-loc-39)
  (= (road-length city-loc-164 city-loc-39) 21)
  ; 3178,2705 -> 2996,2794
  (road city-loc-39 city-loc-164)
  (= (road-length city-loc-39 city-loc-164) 21)
  ; 2996,2794 -> 2913,2896
  (road city-loc-164 city-loc-69)
  (= (road-length city-loc-164 city-loc-69) 14)
  ; 2913,2896 -> 2996,2794
  (road city-loc-69 city-loc-164)
  (= (road-length city-loc-69 city-loc-164) 14)
  ; 2996,2794 -> 3168,2829
  (road city-loc-164 city-loc-122)
  (= (road-length city-loc-164 city-loc-122) 18)
  ; 3168,2829 -> 2996,2794
  (road city-loc-122 city-loc-164)
  (= (road-length city-loc-122 city-loc-164) 18)
  ; 341,2929 -> 314,2753
  (road city-loc-165 city-loc-48)
  (= (road-length city-loc-165 city-loc-48) 18)
  ; 314,2753 -> 341,2929
  (road city-loc-48 city-loc-165)
  (= (road-length city-loc-48 city-loc-165) 18)
  ; 341,2929 -> 312,3114
  (road city-loc-165 city-loc-100)
  (= (road-length city-loc-165 city-loc-100) 19)
  ; 312,3114 -> 341,2929
  (road city-loc-100 city-loc-165)
  (= (road-length city-loc-100 city-loc-165) 19)
  ; 341,2929 -> 464,2808
  (road city-loc-165 city-loc-117)
  (= (road-length city-loc-165 city-loc-117) 18)
  ; 464,2808 -> 341,2929
  (road city-loc-117 city-loc-165)
  (= (road-length city-loc-117 city-loc-165) 18)
  ; 1635,644 -> 1746,657
  (road city-loc-167 city-loc-76)
  (= (road-length city-loc-167 city-loc-76) 12)
  ; 1746,657 -> 1635,644
  (road city-loc-76 city-loc-167)
  (= (road-length city-loc-76 city-loc-167) 12)
  ; 1696,1379 -> 1749,1594
  (road city-loc-168 city-loc-47)
  (= (road-length city-loc-168 city-loc-47) 23)
  ; 1749,1594 -> 1696,1379
  (road city-loc-47 city-loc-168)
  (= (road-length city-loc-47 city-loc-168) 23)
  ; 1696,1379 -> 1860,1403
  (road city-loc-168 city-loc-75)
  (= (road-length city-loc-168 city-loc-75) 17)
  ; 1860,1403 -> 1696,1379
  (road city-loc-75 city-loc-168)
  (= (road-length city-loc-75 city-loc-168) 17)
  ; 493,2297 -> 506,2115
  (road city-loc-169 city-loc-91)
  (= (road-length city-loc-169 city-loc-91) 19)
  ; 506,2115 -> 493,2297
  (road city-loc-91 city-loc-169)
  (= (road-length city-loc-91 city-loc-169) 19)
  ; 493,2297 -> 643,2339
  (road city-loc-169 city-loc-97)
  (= (road-length city-loc-169 city-loc-97) 16)
  ; 643,2339 -> 493,2297
  (road city-loc-97 city-loc-169)
  (= (road-length city-loc-97 city-loc-169) 16)
  ; 493,2297 -> 468,2518
  (road city-loc-169 city-loc-129)
  (= (road-length city-loc-169 city-loc-129) 23)
  ; 468,2518 -> 493,2297
  (road city-loc-129 city-loc-169)
  (= (road-length city-loc-129 city-loc-169) 23)
  ; 2139,1186 -> 2328,1204
  (road city-loc-170 city-loc-31)
  (= (road-length city-loc-170 city-loc-31) 19)
  ; 2328,1204 -> 2139,1186
  (road city-loc-31 city-loc-170)
  (= (road-length city-loc-31 city-loc-170) 19)
  ; 2139,1186 -> 2117,1045
  (road city-loc-170 city-loc-135)
  (= (road-length city-loc-170 city-loc-135) 15)
  ; 2117,1045 -> 2139,1186
  (road city-loc-135 city-loc-170)
  (= (road-length city-loc-135 city-loc-170) 15)
  ; 3071,636 -> 3088,801
  (road city-loc-171 city-loc-141)
  (= (road-length city-loc-171 city-loc-141) 17)
  ; 3088,801 -> 3071,636
  (road city-loc-141 city-loc-171)
  (= (road-length city-loc-141 city-loc-171) 17)
  ; 3071,636 -> 3232,523
  (road city-loc-171 city-loc-152)
  (= (road-length city-loc-171 city-loc-152) 20)
  ; 3232,523 -> 3071,636
  (road city-loc-152 city-loc-171)
  (= (road-length city-loc-152 city-loc-171) 20)
  ; 2576,3232 -> 2722,3320
  (road city-loc-172 city-loc-5)
  (= (road-length city-loc-172 city-loc-5) 17)
  ; 2722,3320 -> 2576,3232
  (road city-loc-5 city-loc-172)
  (= (road-length city-loc-5 city-loc-172) 17)
  ; 2576,3232 -> 2576,3090
  (road city-loc-172 city-loc-73)
  (= (road-length city-loc-172 city-loc-73) 15)
  ; 2576,3090 -> 2576,3232
  (road city-loc-73 city-loc-172)
  (= (road-length city-loc-73 city-loc-172) 15)
  ; 1839,893 -> 2026,851
  (road city-loc-173 city-loc-23)
  (= (road-length city-loc-173 city-loc-23) 20)
  ; 2026,851 -> 1839,893
  (road city-loc-23 city-loc-173)
  (= (road-length city-loc-23 city-loc-173) 20)
  ; 1839,893 -> 1885,735
  (road city-loc-173 city-loc-110)
  (= (road-length city-loc-173 city-loc-110) 17)
  ; 1885,735 -> 1839,893
  (road city-loc-110 city-loc-173)
  (= (road-length city-loc-110 city-loc-173) 17)
  ; 1839,893 -> 1707,908
  (road city-loc-173 city-loc-153)
  (= (road-length city-loc-173 city-loc-153) 14)
  ; 1707,908 -> 1839,893
  (road city-loc-153 city-loc-173)
  (= (road-length city-loc-153 city-loc-173) 14)
  ; 2684,1740 -> 2745,1832
  (road city-loc-174 city-loc-102)
  (= (road-length city-loc-174 city-loc-102) 11)
  ; 2745,1832 -> 2684,1740
  (road city-loc-102 city-loc-174)
  (= (road-length city-loc-102 city-loc-174) 11)
  ; 1957,510 -> 1915,350
  (road city-loc-175 city-loc-10)
  (= (road-length city-loc-175 city-loc-10) 17)
  ; 1915,350 -> 1957,510
  (road city-loc-10 city-loc-175)
  (= (road-length city-loc-10 city-loc-175) 17)
  ; 476,1204 -> 387,1131
  (road city-loc-176 city-loc-49)
  (= (road-length city-loc-176 city-loc-49) 12)
  ; 387,1131 -> 476,1204
  (road city-loc-49 city-loc-176)
  (= (road-length city-loc-49 city-loc-176) 12)
  ; 476,1204 -> 565,1399
  (road city-loc-176 city-loc-70)
  (= (road-length city-loc-176 city-loc-70) 22)
  ; 565,1399 -> 476,1204
  (road city-loc-70 city-loc-176)
  (= (road-length city-loc-70 city-loc-176) 22)
  ; 476,1204 -> 439,998
  (road city-loc-176 city-loc-93)
  (= (road-length city-loc-176 city-loc-93) 21)
  ; 439,998 -> 476,1204
  (road city-loc-93 city-loc-176)
  (= (road-length city-loc-93 city-loc-176) 21)
  ; 476,1204 -> 610,1094
  (road city-loc-176 city-loc-116)
  (= (road-length city-loc-176 city-loc-116) 18)
  ; 610,1094 -> 476,1204
  (road city-loc-116 city-loc-176)
  (= (road-length city-loc-116 city-loc-176) 18)
  ; 2069,2335 -> 2149,2466
  (road city-loc-177 city-loc-4)
  (= (road-length city-loc-177 city-loc-4) 16)
  ; 2149,2466 -> 2069,2335
  (road city-loc-4 city-loc-177)
  (= (road-length city-loc-4 city-loc-177) 16)
  ; 2069,2335 -> 2123,2146
  (road city-loc-177 city-loc-7)
  (= (road-length city-loc-177 city-loc-7) 20)
  ; 2123,2146 -> 2069,2335
  (road city-loc-7 city-loc-177)
  (= (road-length city-loc-7 city-loc-177) 20)
  ; 2069,2335 -> 1907,2363
  (road city-loc-177 city-loc-51)
  (= (road-length city-loc-177 city-loc-51) 17)
  ; 1907,2363 -> 2069,2335
  (road city-loc-51 city-loc-177)
  (= (road-length city-loc-51 city-loc-177) 17)
  ; 1214,2084 -> 1107,2111
  (road city-loc-178 city-loc-2)
  (= (road-length city-loc-178 city-loc-2) 11)
  ; 1107,2111 -> 1214,2084
  (road city-loc-2 city-loc-178)
  (= (road-length city-loc-2 city-loc-178) 11)
  ; 1214,2084 -> 1198,2223
  (road city-loc-178 city-loc-78)
  (= (road-length city-loc-178 city-loc-78) 14)
  ; 1198,2223 -> 1214,2084
  (road city-loc-78 city-loc-178)
  (= (road-length city-loc-78 city-loc-178) 14)
  ; 1335,1574 -> 1306,1756
  (road city-loc-179 city-loc-90)
  (= (road-length city-loc-179 city-loc-90) 19)
  ; 1306,1756 -> 1335,1574
  (road city-loc-90 city-loc-179)
  (= (road-length city-loc-90 city-loc-179) 19)
  ; 1335,1574 -> 1349,1405
  (road city-loc-179 city-loc-104)
  (= (road-length city-loc-179 city-loc-104) 17)
  ; 1349,1405 -> 1335,1574
  (road city-loc-104 city-loc-179)
  (= (road-length city-loc-104 city-loc-179) 17)
  ; 2445,2543 -> 2593,2525
  (road city-loc-180 city-loc-32)
  (= (road-length city-loc-180 city-loc-32) 15)
  ; 2593,2525 -> 2445,2543
  (road city-loc-32 city-loc-180)
  (= (road-length city-loc-32 city-loc-180) 15)
  ; 15,2041 -> 201,1973
  (road city-loc-181 city-loc-15)
  (= (road-length city-loc-181 city-loc-15) 20)
  ; 201,1973 -> 15,2041
  (road city-loc-15 city-loc-181)
  (= (road-length city-loc-15 city-loc-181) 20)
  ; 15,2041 -> 61,1833
  (road city-loc-181 city-loc-119)
  (= (road-length city-loc-181 city-loc-119) 22)
  ; 61,1833 -> 15,2041
  (road city-loc-119 city-loc-181)
  (= (road-length city-loc-119 city-loc-181) 22)
  ; 2626,2909 -> 2576,3090
  (road city-loc-182 city-loc-73)
  (= (road-length city-loc-182 city-loc-73) 19)
  ; 2576,3090 -> 2626,2909
  (road city-loc-73 city-loc-182)
  (= (road-length city-loc-73 city-loc-182) 19)
  ; 2626,2909 -> 2428,2938
  (road city-loc-182 city-loc-146)
  (= (road-length city-loc-182 city-loc-146) 20)
  ; 2428,2938 -> 2626,2909
  (road city-loc-146 city-loc-182)
  (= (road-length city-loc-146 city-loc-182) 20)
  ; 1980,1864 -> 1879,1753
  (road city-loc-183 city-loc-162)
  (= (road-length city-loc-183 city-loc-162) 15)
  ; 1879,1753 -> 1980,1864
  (road city-loc-162 city-loc-183)
  (= (road-length city-loc-162 city-loc-183) 15)
  ; 1040,1317 -> 1000,1441
  (road city-loc-184 city-loc-120)
  (= (road-length city-loc-184 city-loc-120) 13)
  ; 1000,1441 -> 1040,1317
  (road city-loc-120 city-loc-184)
  (= (road-length city-loc-120 city-loc-184) 13)
  ; 1040,1317 -> 1127,1228
  (road city-loc-184 city-loc-148)
  (= (road-length city-loc-184 city-loc-148) 13)
  ; 1127,1228 -> 1040,1317
  (road city-loc-148 city-loc-184)
  (= (road-length city-loc-148 city-loc-184) 13)
  ; 2700,2631 -> 2593,2525
  (road city-loc-185 city-loc-32)
  (= (road-length city-loc-185 city-loc-32) 16)
  ; 2593,2525 -> 2700,2631
  (road city-loc-32 city-loc-185)
  (= (road-length city-loc-32 city-loc-185) 16)
  ; 2089,527 -> 2244,372
  (road city-loc-186 city-loc-50)
  (= (road-length city-loc-186 city-loc-50) 22)
  ; 2244,372 -> 2089,527
  (road city-loc-50 city-loc-186)
  (= (road-length city-loc-50 city-loc-186) 22)
  ; 2089,527 -> 1957,510
  (road city-loc-186 city-loc-175)
  (= (road-length city-loc-186 city-loc-175) 14)
  ; 1957,510 -> 2089,527
  (road city-loc-175 city-loc-186)
  (= (road-length city-loc-175 city-loc-186) 14)
  ; 1400,2485 -> 1530,2323
  (road city-loc-187 city-loc-21)
  (= (road-length city-loc-187 city-loc-21) 21)
  ; 1530,2323 -> 1400,2485
  (road city-loc-21 city-loc-187)
  (= (road-length city-loc-21 city-loc-187) 21)
  ; 1400,2485 -> 1516,2564
  (road city-loc-187 city-loc-63)
  (= (road-length city-loc-187 city-loc-63) 14)
  ; 1516,2564 -> 1400,2485
  (road city-loc-63 city-loc-187)
  (= (road-length city-loc-63 city-loc-187) 14)
  ; 3354,1117 -> 3299,1019
  (road city-loc-188 city-loc-12)
  (= (road-length city-loc-188 city-loc-12) 12)
  ; 3299,1019 -> 3354,1117
  (road city-loc-12 city-loc-188)
  (= (road-length city-loc-12 city-loc-188) 12)
  ; 3354,1117 -> 3142,1128
  (road city-loc-188 city-loc-54)
  (= (road-length city-loc-188 city-loc-54) 22)
  ; 3142,1128 -> 3354,1117
  (road city-loc-54 city-loc-188)
  (= (road-length city-loc-54 city-loc-188) 22)
  ; 590,300 -> 633,441
  (road city-loc-189 city-loc-14)
  (= (road-length city-loc-189 city-loc-14) 15)
  ; 633,441 -> 590,300
  (road city-loc-14 city-loc-189)
  (= (road-length city-loc-14 city-loc-189) 15)
  ; 590,300 -> 483,218
  (road city-loc-189 city-loc-99)
  (= (road-length city-loc-189 city-loc-99) 14)
  ; 483,218 -> 590,300
  (road city-loc-99 city-loc-189)
  (= (road-length city-loc-99 city-loc-189) 14)
  ; 979,2362 -> 865,2537
  (road city-loc-190 city-loc-85)
  (= (road-length city-loc-190 city-loc-85) 21)
  ; 865,2537 -> 979,2362
  (road city-loc-85 city-loc-190)
  (= (road-length city-loc-85 city-loc-190) 21)
  ; 3113,2129 -> 3272,2233
  (road city-loc-192 city-loc-67)
  (= (road-length city-loc-192 city-loc-67) 19)
  ; 3272,2233 -> 3113,2129
  (road city-loc-67 city-loc-192)
  (= (road-length city-loc-67 city-loc-192) 19)
  ; 810,1332 -> 1000,1441
  (road city-loc-193 city-loc-120)
  (= (road-length city-loc-193 city-loc-120) 22)
  ; 1000,1441 -> 810,1332
  (road city-loc-120 city-loc-193)
  (= (road-length city-loc-120 city-loc-193) 22)
  ; 810,1332 -> 817,1204
  (road city-loc-193 city-loc-166)
  (= (road-length city-loc-193 city-loc-166) 13)
  ; 817,1204 -> 810,1332
  (road city-loc-166 city-loc-193)
  (= (road-length city-loc-166 city-loc-193) 13)
  ; 2936,3298 -> 2722,3320
  (road city-loc-195 city-loc-5)
  (= (road-length city-loc-195 city-loc-5) 22)
  ; 2722,3320 -> 2936,3298
  (road city-loc-5 city-loc-195)
  (= (road-length city-loc-5 city-loc-195) 22)
  ; 1831,1936 -> 1752,1853
  (road city-loc-196 city-loc-82)
  (= (road-length city-loc-196 city-loc-82) 12)
  ; 1752,1853 -> 1831,1936
  (road city-loc-82 city-loc-196)
  (= (road-length city-loc-82 city-loc-196) 12)
  ; 1831,1936 -> 1879,1753
  (road city-loc-196 city-loc-162)
  (= (road-length city-loc-196 city-loc-162) 19)
  ; 1879,1753 -> 1831,1936
  (road city-loc-162 city-loc-196)
  (= (road-length city-loc-162 city-loc-196) 19)
  ; 1831,1936 -> 1980,1864
  (road city-loc-196 city-loc-183)
  (= (road-length city-loc-196 city-loc-183) 17)
  ; 1980,1864 -> 1831,1936
  (road city-loc-183 city-loc-196)
  (= (road-length city-loc-183 city-loc-196) 17)
  ; 260,1224 -> 387,1131
  (road city-loc-197 city-loc-49)
  (= (road-length city-loc-197 city-loc-49) 16)
  ; 387,1131 -> 260,1224
  (road city-loc-49 city-loc-197)
  (= (road-length city-loc-49 city-loc-197) 16)
  ; 260,1224 -> 63,1219
  (road city-loc-197 city-loc-60)
  (= (road-length city-loc-197 city-loc-60) 20)
  ; 63,1219 -> 260,1224
  (road city-loc-60 city-loc-197)
  (= (road-length city-loc-60 city-loc-197) 20)
  ; 260,1224 -> 332,1429
  (road city-loc-197 city-loc-108)
  (= (road-length city-loc-197 city-loc-108) 22)
  ; 332,1429 -> 260,1224
  (road city-loc-108 city-loc-197)
  (= (road-length city-loc-108 city-loc-197) 22)
  ; 260,1224 -> 96,1101
  (road city-loc-197 city-loc-127)
  (= (road-length city-loc-197 city-loc-127) 21)
  ; 96,1101 -> 260,1224
  (road city-loc-127 city-loc-197)
  (= (road-length city-loc-127 city-loc-197) 21)
  ; 260,1224 -> 476,1204
  (road city-loc-197 city-loc-176)
  (= (road-length city-loc-197 city-loc-176) 22)
  ; 476,1204 -> 260,1224
  (road city-loc-176 city-loc-197)
  (= (road-length city-loc-176 city-loc-197) 22)
  ; 363,1548 -> 314,1670
  (road city-loc-198 city-loc-19)
  (= (road-length city-loc-198 city-loc-19) 14)
  ; 314,1670 -> 363,1548
  (road city-loc-19 city-loc-198)
  (= (road-length city-loc-19 city-loc-198) 14)
  ; 363,1548 -> 332,1429
  (road city-loc-198 city-loc-108)
  (= (road-length city-loc-198 city-loc-108) 13)
  ; 332,1429 -> 363,1548
  (road city-loc-108 city-loc-198)
  (= (road-length city-loc-108 city-loc-198) 13)
  ; 285,1332 -> 332,1429
  (road city-loc-200 city-loc-108)
  (= (road-length city-loc-200 city-loc-108) 11)
  ; 332,1429 -> 285,1332
  (road city-loc-108 city-loc-200)
  (= (road-length city-loc-108 city-loc-200) 11)
  ; 285,1332 -> 260,1224
  (road city-loc-200 city-loc-197)
  (= (road-length city-loc-200 city-loc-197) 12)
  ; 260,1224 -> 285,1332
  (road city-loc-197 city-loc-200)
  (= (road-length city-loc-197 city-loc-200) 12)
  ; 320,2439 -> 370,2588
  (road city-loc-201 city-loc-92)
  (= (road-length city-loc-201 city-loc-92) 16)
  ; 370,2588 -> 320,2439
  (road city-loc-92 city-loc-201)
  (= (road-length city-loc-92 city-loc-201) 16)
  ; 320,2439 -> 468,2518
  (road city-loc-201 city-loc-129)
  (= (road-length city-loc-201 city-loc-129) 17)
  ; 468,2518 -> 320,2439
  (road city-loc-129 city-loc-201)
  (= (road-length city-loc-129 city-loc-201) 17)
  ; 320,2439 -> 215,2364
  (road city-loc-201 city-loc-199)
  (= (road-length city-loc-201 city-loc-199) 13)
  ; 215,2364 -> 320,2439
  (road city-loc-199 city-loc-201)
  (= (road-length city-loc-199 city-loc-201) 13)
  ; 1386,2259 -> 1530,2323
  (road city-loc-202 city-loc-21)
  (= (road-length city-loc-202 city-loc-21) 16)
  ; 1530,2323 -> 1386,2259
  (road city-loc-21 city-loc-202)
  (= (road-length city-loc-21 city-loc-202) 16)
  ; 1386,2259 -> 1198,2223
  (road city-loc-202 city-loc-78)
  (= (road-length city-loc-202 city-loc-78) 20)
  ; 1198,2223 -> 1386,2259
  (road city-loc-78 city-loc-202)
  (= (road-length city-loc-78 city-loc-202) 20)
  ; 1841,496 -> 1915,350
  (road city-loc-203 city-loc-10)
  (= (road-length city-loc-203 city-loc-10) 17)
  ; 1915,350 -> 1841,496
  (road city-loc-10 city-loc-203)
  (= (road-length city-loc-10 city-loc-203) 17)
  ; 1841,496 -> 1746,657
  (road city-loc-203 city-loc-76)
  (= (road-length city-loc-203 city-loc-76) 19)
  ; 1746,657 -> 1841,496
  (road city-loc-76 city-loc-203)
  (= (road-length city-loc-76 city-loc-203) 19)
  ; 1841,496 -> 1957,510
  (road city-loc-203 city-loc-175)
  (= (road-length city-loc-203 city-loc-175) 12)
  ; 1957,510 -> 1841,496
  (road city-loc-175 city-loc-203)
  (= (road-length city-loc-175 city-loc-203) 12)
  ; 197,2665 -> 314,2753
  (road city-loc-204 city-loc-48)
  (= (road-length city-loc-204 city-loc-48) 15)
  ; 314,2753 -> 197,2665
  (road city-loc-48 city-loc-204)
  (= (road-length city-loc-48 city-loc-204) 15)
  ; 197,2665 -> 370,2588
  (road city-loc-204 city-loc-92)
  (= (road-length city-loc-204 city-loc-92) 19)
  ; 370,2588 -> 197,2665
  (road city-loc-92 city-loc-204)
  (= (road-length city-loc-92 city-loc-204) 19)
  ; 2947,765 -> 2831,676
  (road city-loc-205 city-loc-27)
  (= (road-length city-loc-205 city-loc-27) 15)
  ; 2831,676 -> 2947,765
  (road city-loc-27 city-loc-205)
  (= (road-length city-loc-27 city-loc-205) 15)
  ; 2947,765 -> 2880,975
  (road city-loc-205 city-loc-55)
  (= (road-length city-loc-205 city-loc-55) 22)
  ; 2880,975 -> 2947,765
  (road city-loc-55 city-loc-205)
  (= (road-length city-loc-55 city-loc-205) 22)
  ; 2947,765 -> 3088,801
  (road city-loc-205 city-loc-141)
  (= (road-length city-loc-205 city-loc-141) 15)
  ; 3088,801 -> 2947,765
  (road city-loc-141 city-loc-205)
  (= (road-length city-loc-141 city-loc-205) 15)
  ; 2947,765 -> 3071,636
  (road city-loc-205 city-loc-171)
  (= (road-length city-loc-205 city-loc-171) 18)
  ; 3071,636 -> 2947,765
  (road city-loc-171 city-loc-205)
  (= (road-length city-loc-171 city-loc-205) 18)
  ; 4,1319 -> 63,1219
  (road city-loc-206 city-loc-60)
  (= (road-length city-loc-206 city-loc-60) 12)
  ; 63,1219 -> 4,1319
  (road city-loc-60 city-loc-206)
  (= (road-length city-loc-60 city-loc-206) 12)
  ; 1443,592 -> 1259,692
  (road city-loc-207 city-loc-68)
  (= (road-length city-loc-207 city-loc-68) 21)
  ; 1259,692 -> 1443,592
  (road city-loc-68 city-loc-207)
  (= (road-length city-loc-68 city-loc-207) 21)
  ; 1443,592 -> 1390,780
  (road city-loc-207 city-loc-143)
  (= (road-length city-loc-207 city-loc-143) 20)
  ; 1390,780 -> 1443,592
  (road city-loc-143 city-loc-207)
  (= (road-length city-loc-143 city-loc-207) 20)
  ; 1443,592 -> 1363,475
  (road city-loc-207 city-loc-155)
  (= (road-length city-loc-207 city-loc-155) 15)
  ; 1363,475 -> 1443,592
  (road city-loc-155 city-loc-207)
  (= (road-length city-loc-155 city-loc-207) 15)
  ; 1443,592 -> 1635,644
  (road city-loc-207 city-loc-167)
  (= (road-length city-loc-207 city-loc-167) 20)
  ; 1635,644 -> 1443,592
  (road city-loc-167 city-loc-207)
  (= (road-length city-loc-167 city-loc-207) 20)
  ; 84,2210 -> 15,2041
  (road city-loc-208 city-loc-181)
  (= (road-length city-loc-208 city-loc-181) 19)
  ; 15,2041 -> 84,2210
  (road city-loc-181 city-loc-208)
  (= (road-length city-loc-181 city-loc-208) 19)
  ; 84,2210 -> 215,2364
  (road city-loc-208 city-loc-199)
  (= (road-length city-loc-208 city-loc-199) 21)
  ; 215,2364 -> 84,2210
  (road city-loc-199 city-loc-208)
  (= (road-length city-loc-199 city-loc-208) 21)
  ; 2757,455 -> 2665,605
  (road city-loc-210 city-loc-3)
  (= (road-length city-loc-210 city-loc-3) 18)
  ; 2665,605 -> 2757,455
  (road city-loc-3 city-loc-210)
  (= (road-length city-loc-3 city-loc-210) 18)
  ; 2757,455 -> 2602,480
  (road city-loc-210 city-loc-13)
  (= (road-length city-loc-210 city-loc-13) 16)
  ; 2602,480 -> 2757,455
  (road city-loc-13 city-loc-210)
  (= (road-length city-loc-13 city-loc-210) 16)
  ; 2757,455 -> 2821,261
  (road city-loc-210 city-loc-118)
  (= (road-length city-loc-210 city-loc-118) 21)
  ; 2821,261 -> 2757,455
  (road city-loc-118 city-loc-210)
  (= (road-length city-loc-118 city-loc-210) 21)
  ; 2618,1107 -> 2526,1309
  (road city-loc-211 city-loc-20)
  (= (road-length city-loc-211 city-loc-20) 23)
  ; 2526,1309 -> 2618,1107
  (road city-loc-20 city-loc-211)
  (= (road-length city-loc-20 city-loc-211) 23)
  ; 2618,1107 -> 2461,1045
  (road city-loc-211 city-loc-94)
  (= (road-length city-loc-211 city-loc-94) 17)
  ; 2461,1045 -> 2618,1107
  (road city-loc-94 city-loc-211)
  (= (road-length city-loc-94 city-loc-211) 17)
  ; 153,281 -> 278,314
  (road city-loc-212 city-loc-209)
  (= (road-length city-loc-212 city-loc-209) 13)
  ; 278,314 -> 153,281
  (road city-loc-209 city-loc-212)
  (= (road-length city-loc-209 city-loc-212) 13)
  ; 429,3365 -> 291,3337
  (road city-loc-213 city-loc-52)
  (= (road-length city-loc-213 city-loc-52) 15)
  ; 291,3337 -> 429,3365
  (road city-loc-52 city-loc-213)
  (= (road-length city-loc-52 city-loc-213) 15)
  ; 336,142 -> 387,47
  (road city-loc-215 city-loc-1)
  (= (road-length city-loc-215 city-loc-1) 11)
  ; 387,47 -> 336,142
  (road city-loc-1 city-loc-215)
  (= (road-length city-loc-1 city-loc-215) 11)
  ; 336,142 -> 483,218
  (road city-loc-215 city-loc-99)
  (= (road-length city-loc-215 city-loc-99) 17)
  ; 483,218 -> 336,142
  (road city-loc-99 city-loc-215)
  (= (road-length city-loc-99 city-loc-215) 17)
  ; 336,142 -> 278,314
  (road city-loc-215 city-loc-209)
  (= (road-length city-loc-215 city-loc-209) 19)
  ; 278,314 -> 336,142
  (road city-loc-209 city-loc-215)
  (= (road-length city-loc-209 city-loc-215) 19)
  ; 118,2836 -> 314,2753
  (road city-loc-216 city-loc-48)
  (= (road-length city-loc-216 city-loc-48) 22)
  ; 314,2753 -> 118,2836
  (road city-loc-48 city-loc-216)
  (= (road-length city-loc-48 city-loc-216) 22)
  ; 118,2836 -> 113,3053
  (road city-loc-216 city-loc-96)
  (= (road-length city-loc-216 city-loc-96) 22)
  ; 113,3053 -> 118,2836
  (road city-loc-96 city-loc-216)
  (= (road-length city-loc-96 city-loc-216) 22)
  ; 118,2836 -> 197,2665
  (road city-loc-216 city-loc-204)
  (= (road-length city-loc-216 city-loc-204) 19)
  ; 197,2665 -> 118,2836
  (road city-loc-204 city-loc-216)
  (= (road-length city-loc-204 city-loc-216) 19)
  ; 1893,1246 -> 1860,1403
  (road city-loc-217 city-loc-75)
  (= (road-length city-loc-217 city-loc-75) 16)
  ; 1860,1403 -> 1893,1246
  (road city-loc-75 city-loc-217)
  (= (road-length city-loc-75 city-loc-217) 16)
  ; 712,2858 -> 591,2996
  (road city-loc-218 city-loc-86)
  (= (road-length city-loc-218 city-loc-86) 19)
  ; 591,2996 -> 712,2858
  (road city-loc-86 city-loc-218)
  (= (road-length city-loc-86 city-loc-218) 19)
  ; 712,2858 -> 626,2722
  (road city-loc-218 city-loc-159)
  (= (road-length city-loc-218 city-loc-159) 17)
  ; 626,2722 -> 712,2858
  (road city-loc-159 city-loc-218)
  (= (road-length city-loc-159 city-loc-218) 17)
  ; 1963,229 -> 1915,350
  (road city-loc-219 city-loc-10)
  (= (road-length city-loc-219 city-loc-10) 13)
  ; 1915,350 -> 1963,229
  (road city-loc-10 city-loc-219)
  (= (road-length city-loc-10 city-loc-219) 13)
  ; 1963,229 -> 2121,142
  (road city-loc-219 city-loc-45)
  (= (road-length city-loc-219 city-loc-45) 18)
  ; 2121,142 -> 1963,229
  (road city-loc-45 city-loc-219)
  (= (road-length city-loc-45 city-loc-219) 18)
  ; 2258,1075 -> 2328,1204
  (road city-loc-220 city-loc-31)
  (= (road-length city-loc-220 city-loc-31) 15)
  ; 2328,1204 -> 2258,1075
  (road city-loc-31 city-loc-220)
  (= (road-length city-loc-31 city-loc-220) 15)
  ; 2258,1075 -> 2461,1045
  (road city-loc-220 city-loc-94)
  (= (road-length city-loc-220 city-loc-94) 21)
  ; 2461,1045 -> 2258,1075
  (road city-loc-94 city-loc-220)
  (= (road-length city-loc-94 city-loc-220) 21)
  ; 2258,1075 -> 2117,1045
  (road city-loc-220 city-loc-135)
  (= (road-length city-loc-220 city-loc-135) 15)
  ; 2117,1045 -> 2258,1075
  (road city-loc-135 city-loc-220)
  (= (road-length city-loc-135 city-loc-220) 15)
  ; 2258,1075 -> 2139,1186
  (road city-loc-220 city-loc-170)
  (= (road-length city-loc-220 city-loc-170) 17)
  ; 2139,1186 -> 2258,1075
  (road city-loc-170 city-loc-220)
  (= (road-length city-loc-170 city-loc-220) 17)
  ; 2544,2651 -> 2593,2525
  (road city-loc-221 city-loc-32)
  (= (road-length city-loc-221 city-loc-32) 14)
  ; 2593,2525 -> 2544,2651
  (road city-loc-32 city-loc-221)
  (= (road-length city-loc-32 city-loc-221) 14)
  ; 2544,2651 -> 2445,2543
  (road city-loc-221 city-loc-180)
  (= (road-length city-loc-221 city-loc-180) 15)
  ; 2445,2543 -> 2544,2651
  (road city-loc-180 city-loc-221)
  (= (road-length city-loc-180 city-loc-221) 15)
  ; 2544,2651 -> 2700,2631
  (road city-loc-221 city-loc-185)
  (= (road-length city-loc-221 city-loc-185) 16)
  ; 2700,2631 -> 2544,2651
  (road city-loc-185 city-loc-221)
  (= (road-length city-loc-185 city-loc-221) 16)
  ; 2772,1074 -> 2880,975
  (road city-loc-222 city-loc-55)
  (= (road-length city-loc-222 city-loc-55) 15)
  ; 2880,975 -> 2772,1074
  (road city-loc-55 city-loc-222)
  (= (road-length city-loc-55 city-loc-222) 15)
  ; 2772,1074 -> 2948,1159
  (road city-loc-222 city-loc-98)
  (= (road-length city-loc-222 city-loc-98) 20)
  ; 2948,1159 -> 2772,1074
  (road city-loc-98 city-loc-222)
  (= (road-length city-loc-98 city-loc-222) 20)
  ; 2772,1074 -> 2618,1107
  (road city-loc-222 city-loc-211)
  (= (road-length city-loc-222 city-loc-211) 16)
  ; 2618,1107 -> 2772,1074
  (road city-loc-211 city-loc-222)
  (= (road-length city-loc-211 city-loc-222) 16)
  ; 1119,1781 -> 1306,1756
  (road city-loc-223 city-loc-90)
  (= (road-length city-loc-223 city-loc-90) 19)
  ; 1306,1756 -> 1119,1781
  (road city-loc-90 city-loc-223)
  (= (road-length city-loc-90 city-loc-223) 19)
  ; 1119,1781 -> 984,1745
  (road city-loc-223 city-loc-107)
  (= (road-length city-loc-223 city-loc-107) 14)
  ; 984,1745 -> 1119,1781
  (road city-loc-107 city-loc-223)
  (= (road-length city-loc-107 city-loc-223) 14)
  ; 2532,2396 -> 2593,2525
  (road city-loc-224 city-loc-32)
  (= (road-length city-loc-224 city-loc-32) 15)
  ; 2593,2525 -> 2532,2396
  (road city-loc-32 city-loc-224)
  (= (road-length city-loc-32 city-loc-224) 15)
  ; 2532,2396 -> 2645,2256
  (road city-loc-224 city-loc-72)
  (= (road-length city-loc-224 city-loc-72) 18)
  ; 2645,2256 -> 2532,2396
  (road city-loc-72 city-loc-224)
  (= (road-length city-loc-72 city-loc-224) 18)
  ; 2532,2396 -> 2413,2307
  (road city-loc-224 city-loc-161)
  (= (road-length city-loc-224 city-loc-161) 15)
  ; 2413,2307 -> 2532,2396
  (road city-loc-161 city-loc-224)
  (= (road-length city-loc-161 city-loc-224) 15)
  ; 2532,2396 -> 2445,2543
  (road city-loc-224 city-loc-180)
  (= (road-length city-loc-224 city-loc-180) 18)
  ; 2445,2543 -> 2532,2396
  (road city-loc-180 city-loc-224)
  (= (road-length city-loc-180 city-loc-224) 18)
  ; 1505,400 -> 1640,241
  (road city-loc-225 city-loc-77)
  (= (road-length city-loc-225 city-loc-77) 21)
  ; 1640,241 -> 1505,400
  (road city-loc-77 city-loc-225)
  (= (road-length city-loc-77 city-loc-225) 21)
  ; 1505,400 -> 1363,475
  (road city-loc-225 city-loc-155)
  (= (road-length city-loc-225 city-loc-155) 17)
  ; 1363,475 -> 1505,400
  (road city-loc-155 city-loc-225)
  (= (road-length city-loc-155 city-loc-225) 17)
  ; 1505,400 -> 1443,592
  (road city-loc-225 city-loc-207)
  (= (road-length city-loc-225 city-loc-207) 21)
  ; 1443,592 -> 1505,400
  (road city-loc-207 city-loc-225)
  (= (road-length city-loc-207 city-loc-225) 21)
  ; 1948,1606 -> 1749,1594
  (road city-loc-226 city-loc-47)
  (= (road-length city-loc-226 city-loc-47) 20)
  ; 1749,1594 -> 1948,1606
  (road city-loc-47 city-loc-226)
  (= (road-length city-loc-47 city-loc-226) 20)
  ; 1948,1606 -> 1860,1403
  (road city-loc-226 city-loc-75)
  (= (road-length city-loc-226 city-loc-75) 23)
  ; 1860,1403 -> 1948,1606
  (road city-loc-75 city-loc-226)
  (= (road-length city-loc-75 city-loc-226) 23)
  ; 1948,1606 -> 1879,1753
  (road city-loc-226 city-loc-162)
  (= (road-length city-loc-226 city-loc-162) 17)
  ; 1879,1753 -> 1948,1606
  (road city-loc-162 city-loc-226)
  (= (road-length city-loc-162 city-loc-226) 17)
  ; 1229,1899 -> 1306,1756
  (road city-loc-227 city-loc-90)
  (= (road-length city-loc-227 city-loc-90) 17)
  ; 1306,1756 -> 1229,1899
  (road city-loc-90 city-loc-227)
  (= (road-length city-loc-90 city-loc-227) 17)
  ; 1229,1899 -> 1377,1880
  (road city-loc-227 city-loc-151)
  (= (road-length city-loc-227 city-loc-151) 15)
  ; 1377,1880 -> 1229,1899
  (road city-loc-151 city-loc-227)
  (= (road-length city-loc-151 city-loc-227) 15)
  ; 1229,1899 -> 1214,2084
  (road city-loc-227 city-loc-178)
  (= (road-length city-loc-227 city-loc-178) 19)
  ; 1214,2084 -> 1229,1899
  (road city-loc-178 city-loc-227)
  (= (road-length city-loc-178 city-loc-227) 19)
  ; 1229,1899 -> 1119,1781
  (road city-loc-227 city-loc-223)
  (= (road-length city-loc-227 city-loc-223) 17)
  ; 1119,1781 -> 1229,1899
  (road city-loc-223 city-loc-227)
  (= (road-length city-loc-223 city-loc-227) 17)
  ; 3266,685 -> 3324,811
  (road city-loc-228 city-loc-59)
  (= (road-length city-loc-228 city-loc-59) 14)
  ; 3324,811 -> 3266,685
  (road city-loc-59 city-loc-228)
  (= (road-length city-loc-59 city-loc-228) 14)
  ; 3266,685 -> 3088,801
  (road city-loc-228 city-loc-141)
  (= (road-length city-loc-228 city-loc-141) 22)
  ; 3088,801 -> 3266,685
  (road city-loc-141 city-loc-228)
  (= (road-length city-loc-141 city-loc-228) 22)
  ; 3266,685 -> 3232,523
  (road city-loc-228 city-loc-152)
  (= (road-length city-loc-228 city-loc-152) 17)
  ; 3232,523 -> 3266,685
  (road city-loc-152 city-loc-228)
  (= (road-length city-loc-152 city-loc-228) 17)
  ; 3266,685 -> 3071,636
  (road city-loc-228 city-loc-171)
  (= (road-length city-loc-228 city-loc-171) 21)
  ; 3071,636 -> 3266,685
  (road city-loc-171 city-loc-228)
  (= (road-length city-loc-171 city-loc-228) 21)
  ; 3232,2099 -> 3318,2013
  (road city-loc-229 city-loc-65)
  (= (road-length city-loc-229 city-loc-65) 13)
  ; 3318,2013 -> 3232,2099
  (road city-loc-65 city-loc-229)
  (= (road-length city-loc-65 city-loc-229) 13)
  ; 3232,2099 -> 3272,2233
  (road city-loc-229 city-loc-67)
  (= (road-length city-loc-229 city-loc-67) 14)
  ; 3272,2233 -> 3232,2099
  (road city-loc-67 city-loc-229)
  (= (road-length city-loc-67 city-loc-229) 14)
  ; 3232,2099 -> 3373,2161
  (road city-loc-229 city-loc-150)
  (= (road-length city-loc-229 city-loc-150) 16)
  ; 3373,2161 -> 3232,2099
  (road city-loc-150 city-loc-229)
  (= (road-length city-loc-150 city-loc-229) 16)
  ; 3232,2099 -> 3113,2129
  (road city-loc-229 city-loc-192)
  (= (road-length city-loc-229 city-loc-192) 13)
  ; 3113,2129 -> 3232,2099
  (road city-loc-192 city-loc-229)
  (= (road-length city-loc-192 city-loc-229) 13)
  ; 745,590 -> 633,441
  (road city-loc-230 city-loc-14)
  (= (road-length city-loc-230 city-loc-14) 19)
  ; 633,441 -> 745,590
  (road city-loc-14 city-loc-230)
  (= (road-length city-loc-14 city-loc-230) 19)
  ; 745,590 -> 872,501
  (road city-loc-230 city-loc-106)
  (= (road-length city-loc-230 city-loc-106) 16)
  ; 872,501 -> 745,590
  (road city-loc-106 city-loc-230)
  (= (road-length city-loc-106 city-loc-230) 16)
  ; 745,590 -> 640,770
  (road city-loc-230 city-loc-157)
  (= (road-length city-loc-230 city-loc-157) 21)
  ; 640,770 -> 745,590
  (road city-loc-157 city-loc-230)
  (= (road-length city-loc-157 city-loc-230) 21)
  ; 1325,2664 -> 1412,2780
  (road city-loc-231 city-loc-29)
  (= (road-length city-loc-231 city-loc-29) 15)
  ; 1412,2780 -> 1325,2664
  (road city-loc-29 city-loc-231)
  (= (road-length city-loc-29 city-loc-231) 15)
  ; 1325,2664 -> 1516,2564
  (road city-loc-231 city-loc-63)
  (= (road-length city-loc-231 city-loc-63) 22)
  ; 1516,2564 -> 1325,2664
  (road city-loc-63 city-loc-231)
  (= (road-length city-loc-63 city-loc-231) 22)
  ; 1325,2664 -> 1400,2485
  (road city-loc-231 city-loc-187)
  (= (road-length city-loc-231 city-loc-187) 20)
  ; 1400,2485 -> 1325,2664
  (road city-loc-187 city-loc-231)
  (= (road-length city-loc-187 city-loc-231) 20)
  ; 1743,1216 -> 1646,1076
  (road city-loc-232 city-loc-40)
  (= (road-length city-loc-232 city-loc-40) 17)
  ; 1646,1076 -> 1743,1216
  (road city-loc-40 city-loc-232)
  (= (road-length city-loc-40 city-loc-232) 17)
  ; 1743,1216 -> 1860,1403
  (road city-loc-232 city-loc-75)
  (= (road-length city-loc-232 city-loc-75) 23)
  ; 1860,1403 -> 1743,1216
  (road city-loc-75 city-loc-232)
  (= (road-length city-loc-75 city-loc-232) 23)
  ; 1743,1216 -> 1696,1379
  (road city-loc-232 city-loc-168)
  (= (road-length city-loc-232 city-loc-168) 17)
  ; 1696,1379 -> 1743,1216
  (road city-loc-168 city-loc-232)
  (= (road-length city-loc-168 city-loc-232) 17)
  ; 1743,1216 -> 1893,1246
  (road city-loc-232 city-loc-217)
  (= (road-length city-loc-232 city-loc-217) 16)
  ; 1893,1246 -> 1743,1216
  (road city-loc-217 city-loc-232)
  (= (road-length city-loc-217 city-loc-232) 16)
  ; 2128,1692 -> 2233,1612
  (road city-loc-233 city-loc-57)
  (= (road-length city-loc-233 city-loc-57) 14)
  ; 2233,1612 -> 2128,1692
  (road city-loc-57 city-loc-233)
  (= (road-length city-loc-57 city-loc-233) 14)
  ; 2128,1692 -> 1948,1606
  (road city-loc-233 city-loc-226)
  (= (road-length city-loc-233 city-loc-226) 20)
  ; 1948,1606 -> 2128,1692
  (road city-loc-226 city-loc-233)
  (= (road-length city-loc-226 city-loc-233) 20)
  ; 3247,108 -> 3239,242
  (road city-loc-234 city-loc-35)
  (= (road-length city-loc-234 city-loc-35) 14)
  ; 3239,242 -> 3247,108
  (road city-loc-35 city-loc-234)
  (= (road-length city-loc-35 city-loc-234) 14)
  ; 1082,2799 -> 1165,2972
  (road city-loc-235 city-loc-62)
  (= (road-length city-loc-235 city-loc-62) 20)
  ; 1165,2972 -> 1082,2799
  (road city-loc-62 city-loc-235)
  (= (road-length city-loc-62 city-loc-235) 20)
  ; 1082,2799 -> 1022,2915
  (road city-loc-235 city-loc-160)
  (= (road-length city-loc-235 city-loc-160) 14)
  ; 1022,2915 -> 1082,2799
  (road city-loc-160 city-loc-235)
  (= (road-length city-loc-160 city-loc-235) 14)
  ; 2700,2131 -> 2771,2019
  (road city-loc-236 city-loc-44)
  (= (road-length city-loc-236 city-loc-44) 14)
  ; 2771,2019 -> 2700,2131
  (road city-loc-44 city-loc-236)
  (= (road-length city-loc-44 city-loc-236) 14)
  ; 2700,2131 -> 2645,2256
  (road city-loc-236 city-loc-72)
  (= (road-length city-loc-236 city-loc-72) 14)
  ; 2645,2256 -> 2700,2131
  (road city-loc-72 city-loc-236)
  (= (road-length city-loc-72 city-loc-236) 14)
  ; 2700,2131 -> 2496,2060
  (road city-loc-236 city-loc-140)
  (= (road-length city-loc-236 city-loc-140) 22)
  ; 2496,2060 -> 2700,2131
  (road city-loc-140 city-loc-236)
  (= (road-length city-loc-140 city-loc-236) 22)
  ; 12,3218 -> 113,3053
  (road city-loc-237 city-loc-96)
  (= (road-length city-loc-237 city-loc-96) 20)
  ; 113,3053 -> 12,3218
  (road city-loc-96 city-loc-237)
  (= (road-length city-loc-96 city-loc-237) 20)
  ; 2674,2437 -> 2593,2525
  (road city-loc-238 city-loc-32)
  (= (road-length city-loc-238 city-loc-32) 12)
  ; 2593,2525 -> 2674,2437
  (road city-loc-32 city-loc-238)
  (= (road-length city-loc-32 city-loc-238) 12)
  ; 2674,2437 -> 2645,2256
  (road city-loc-238 city-loc-72)
  (= (road-length city-loc-238 city-loc-72) 19)
  ; 2645,2256 -> 2674,2437
  (road city-loc-72 city-loc-238)
  (= (road-length city-loc-72 city-loc-238) 19)
  ; 2674,2437 -> 2700,2631
  (road city-loc-238 city-loc-185)
  (= (road-length city-loc-238 city-loc-185) 20)
  ; 2700,2631 -> 2674,2437
  (road city-loc-185 city-loc-238)
  (= (road-length city-loc-185 city-loc-238) 20)
  ; 2674,2437 -> 2532,2396
  (road city-loc-238 city-loc-224)
  (= (road-length city-loc-238 city-loc-224) 15)
  ; 2532,2396 -> 2674,2437
  (road city-loc-224 city-loc-238)
  (= (road-length city-loc-224 city-loc-238) 15)
  ; 2718,1591 -> 2684,1740
  (road city-loc-239 city-loc-174)
  (= (road-length city-loc-239 city-loc-174) 16)
  ; 2684,1740 -> 2718,1591
  (road city-loc-174 city-loc-239)
  (= (road-length city-loc-174 city-loc-239) 16)
  ; 2743,2871 -> 2913,2896
  (road city-loc-240 city-loc-69)
  (= (road-length city-loc-240 city-loc-69) 18)
  ; 2913,2896 -> 2743,2871
  (road city-loc-69 city-loc-240)
  (= (road-length city-loc-69 city-loc-240) 18)
  ; 2743,2871 -> 2626,2909
  (road city-loc-240 city-loc-182)
  (= (road-length city-loc-240 city-loc-182) 13)
  ; 2626,2909 -> 2743,2871
  (road city-loc-182 city-loc-240)
  (= (road-length city-loc-182 city-loc-240) 13)
  ; 3148,3337 -> 2936,3298
  (road city-loc-241 city-loc-195)
  (= (road-length city-loc-241 city-loc-195) 22)
  ; 2936,3298 -> 3148,3337
  (road city-loc-195 city-loc-241)
  (= (road-length city-loc-195 city-loc-241) 22)
  ; 3148,3337 -> 3326,3354
  (road city-loc-241 city-loc-214)
  (= (road-length city-loc-241 city-loc-214) 18)
  ; 3326,3354 -> 3148,3337
  (road city-loc-214 city-loc-241)
  (= (road-length city-loc-214 city-loc-241) 18)
  ; 1883,1093 -> 1839,893
  (road city-loc-242 city-loc-173)
  (= (road-length city-loc-242 city-loc-173) 21)
  ; 1839,893 -> 1883,1093
  (road city-loc-173 city-loc-242)
  (= (road-length city-loc-173 city-loc-242) 21)
  ; 1883,1093 -> 1893,1246
  (road city-loc-242 city-loc-217)
  (= (road-length city-loc-242 city-loc-217) 16)
  ; 1893,1246 -> 1883,1093
  (road city-loc-217 city-loc-242)
  (= (road-length city-loc-217 city-loc-242) 16)
  ; 1883,1093 -> 1743,1216
  (road city-loc-242 city-loc-232)
  (= (road-length city-loc-242 city-loc-232) 19)
  ; 1743,1216 -> 1883,1093
  (road city-loc-232 city-loc-242)
  (= (road-length city-loc-232 city-loc-242) 19)
  ; 1652,1938 -> 1752,1853
  (road city-loc-243 city-loc-82)
  (= (road-length city-loc-243 city-loc-82) 14)
  ; 1752,1853 -> 1652,1938
  (road city-loc-82 city-loc-243)
  (= (road-length city-loc-82 city-loc-243) 14)
  ; 1652,1938 -> 1552,1930
  (road city-loc-243 city-loc-144)
  (= (road-length city-loc-243 city-loc-144) 10)
  ; 1552,1930 -> 1652,1938
  (road city-loc-144 city-loc-243)
  (= (road-length city-loc-144 city-loc-243) 10)
  ; 1652,1938 -> 1831,1936
  (road city-loc-243 city-loc-196)
  (= (road-length city-loc-243 city-loc-196) 18)
  ; 1831,1936 -> 1652,1938
  (road city-loc-196 city-loc-243)
  (= (road-length city-loc-196 city-loc-243) 18)
  ; 927,620 -> 872,501
  (road city-loc-244 city-loc-106)
  (= (road-length city-loc-244 city-loc-106) 14)
  ; 872,501 -> 927,620
  (road city-loc-106 city-loc-244)
  (= (road-length city-loc-106 city-loc-244) 14)
  ; 927,620 -> 999,513
  (road city-loc-244 city-loc-136)
  (= (road-length city-loc-244 city-loc-136) 13)
  ; 999,513 -> 927,620
  (road city-loc-136 city-loc-244)
  (= (road-length city-loc-136 city-loc-244) 13)
  ; 927,620 -> 745,590
  (road city-loc-244 city-loc-230)
  (= (road-length city-loc-244 city-loc-230) 19)
  ; 745,590 -> 927,620
  (road city-loc-230 city-loc-244)
  (= (road-length city-loc-230 city-loc-244) 19)
  ; 1536,197 -> 1640,241
  (road city-loc-245 city-loc-77)
  (= (road-length city-loc-245 city-loc-77) 12)
  ; 1640,241 -> 1536,197
  (road city-loc-77 city-loc-245)
  (= (road-length city-loc-77 city-loc-245) 12)
  ; 1536,197 -> 1731,115
  (road city-loc-245 city-loc-133)
  (= (road-length city-loc-245 city-loc-133) 22)
  ; 1731,115 -> 1536,197
  (road city-loc-133 city-loc-245)
  (= (road-length city-loc-133 city-loc-245) 22)
  ; 1536,197 -> 1505,400
  (road city-loc-245 city-loc-225)
  (= (road-length city-loc-245 city-loc-225) 21)
  ; 1505,400 -> 1536,197
  (road city-loc-225 city-loc-245)
  (= (road-length city-loc-225 city-loc-245) 21)
  ; 1752,405 -> 1915,350
  (road city-loc-246 city-loc-10)
  (= (road-length city-loc-246 city-loc-10) 18)
  ; 1915,350 -> 1752,405
  (road city-loc-10 city-loc-246)
  (= (road-length city-loc-10 city-loc-246) 18)
  ; 1752,405 -> 1640,241
  (road city-loc-246 city-loc-77)
  (= (road-length city-loc-246 city-loc-77) 20)
  ; 1640,241 -> 1752,405
  (road city-loc-77 city-loc-246)
  (= (road-length city-loc-77 city-loc-246) 20)
  ; 1752,405 -> 1841,496
  (road city-loc-246 city-loc-203)
  (= (road-length city-loc-246 city-loc-203) 13)
  ; 1841,496 -> 1752,405
  (road city-loc-203 city-loc-246)
  (= (road-length city-loc-203 city-loc-246) 13)
  ; 1309,287 -> 1193,303
  (road city-loc-247 city-loc-124)
  (= (road-length city-loc-247 city-loc-124) 12)
  ; 1193,303 -> 1309,287
  (road city-loc-124 city-loc-247)
  (= (road-length city-loc-124 city-loc-247) 12)
  ; 1309,287 -> 1363,475
  (road city-loc-247 city-loc-155)
  (= (road-length city-loc-247 city-loc-155) 20)
  ; 1363,475 -> 1309,287
  (road city-loc-155 city-loc-247)
  (= (road-length city-loc-155 city-loc-247) 20)
  ; 888,1496 -> 836,1591
  (road city-loc-248 city-loc-61)
  (= (road-length city-loc-248 city-loc-61) 11)
  ; 836,1591 -> 888,1496
  (road city-loc-61 city-loc-248)
  (= (road-length city-loc-61 city-loc-248) 11)
  ; 888,1496 -> 1000,1441
  (road city-loc-248 city-loc-120)
  (= (road-length city-loc-248 city-loc-120) 13)
  ; 1000,1441 -> 888,1496
  (road city-loc-120 city-loc-248)
  (= (road-length city-loc-120 city-loc-248) 13)
  ; 888,1496 -> 810,1332
  (road city-loc-248 city-loc-193)
  (= (road-length city-loc-248 city-loc-193) 19)
  ; 810,1332 -> 888,1496
  (road city-loc-193 city-loc-248)
  (= (road-length city-loc-193 city-loc-248) 19)
  ; 44,3315 -> 12,3218
  (road city-loc-249 city-loc-237)
  (= (road-length city-loc-249 city-loc-237) 11)
  ; 12,3218 -> 44,3315
  (road city-loc-237 city-loc-249)
  (= (road-length city-loc-237 city-loc-249) 11)
  ; 3190,2521 -> 3178,2705
  (road city-loc-250 city-loc-39)
  (= (road-length city-loc-250 city-loc-39) 19)
  ; 3178,2705 -> 3190,2521
  (road city-loc-39 city-loc-250)
  (= (road-length city-loc-39 city-loc-250) 19)
  ; 3190,2521 -> 3296,2572
  (road city-loc-250 city-loc-79)
  (= (road-length city-loc-250 city-loc-79) 12)
  ; 3296,2572 -> 3190,2521
  (road city-loc-79 city-loc-250)
  (= (road-length city-loc-79 city-loc-250) 12)
  ; 3190,2521 -> 3106,2356
  (road city-loc-250 city-loc-87)
  (= (road-length city-loc-250 city-loc-87) 19)
  ; 3106,2356 -> 3190,2521
  (road city-loc-87 city-loc-250)
  (= (road-length city-loc-87 city-loc-250) 19)
  ; 1246,932 -> 1390,780
  (road city-loc-251 city-loc-143)
  (= (road-length city-loc-251 city-loc-143) 21)
  ; 1390,780 -> 1246,932
  (road city-loc-143 city-loc-251)
  (= (road-length city-loc-143 city-loc-251) 21)
  ; 913,2665 -> 865,2537
  (road city-loc-252 city-loc-85)
  (= (road-length city-loc-252 city-loc-85) 14)
  ; 865,2537 -> 913,2665
  (road city-loc-85 city-loc-252)
  (= (road-length city-loc-85 city-loc-252) 14)
  ; 913,2665 -> 1082,2799
  (road city-loc-252 city-loc-235)
  (= (road-length city-loc-252 city-loc-235) 22)
  ; 1082,2799 -> 913,2665
  (road city-loc-235 city-loc-252)
  (= (road-length city-loc-235 city-loc-252) 22)
  ; 1683,3147 -> 1829,3251
  (road city-loc-253 city-loc-6)
  (= (road-length city-loc-253 city-loc-6) 18)
  ; 1829,3251 -> 1683,3147
  (road city-loc-6 city-loc-253)
  (= (road-length city-loc-6 city-loc-253) 18)
  ; 1683,3147 -> 1495,3216
  (road city-loc-253 city-loc-111)
  (= (road-length city-loc-253 city-loc-111) 20)
  ; 1495,3216 -> 1683,3147
  (road city-loc-111 city-loc-253)
  (= (road-length city-loc-111 city-loc-253) 20)
  ; 1683,3147 -> 1555,3061
  (road city-loc-253 city-loc-115)
  (= (road-length city-loc-253 city-loc-115) 16)
  ; 1555,3061 -> 1683,3147
  (road city-loc-115 city-loc-253)
  (= (road-length city-loc-115 city-loc-253) 16)
  ; 2252,2524 -> 2149,2466
  (road city-loc-254 city-loc-4)
  (= (road-length city-loc-254 city-loc-4) 12)
  ; 2149,2466 -> 2252,2524
  (road city-loc-4 city-loc-254)
  (= (road-length city-loc-4 city-loc-254) 12)
  ; 2252,2524 -> 2167,2700
  (road city-loc-254 city-loc-43)
  (= (road-length city-loc-254 city-loc-43) 20)
  ; 2167,2700 -> 2252,2524
  (road city-loc-43 city-loc-254)
  (= (road-length city-loc-43 city-loc-254) 20)
  ; 2252,2524 -> 2445,2543
  (road city-loc-254 city-loc-180)
  (= (road-length city-loc-254 city-loc-180) 20)
  ; 2445,2543 -> 2252,2524
  (road city-loc-180 city-loc-254)
  (= (road-length city-loc-180 city-loc-254) 20)
  ; 2361,3273 -> 2576,3232
  (road city-loc-255 city-loc-172)
  (= (road-length city-loc-255 city-loc-172) 22)
  ; 2576,3232 -> 2361,3273
  (road city-loc-172 city-loc-255)
  (= (road-length city-loc-172 city-loc-255) 22)
  ; 3040,2247 -> 3106,2356
  (road city-loc-256 city-loc-87)
  (= (road-length city-loc-256 city-loc-87) 13)
  ; 3106,2356 -> 3040,2247
  (road city-loc-87 city-loc-256)
  (= (road-length city-loc-87 city-loc-256) 13)
  ; 3040,2247 -> 3113,2129
  (road city-loc-256 city-loc-192)
  (= (road-length city-loc-256 city-loc-192) 14)
  ; 3113,2129 -> 3040,2247
  (road city-loc-192 city-loc-256)
  (= (road-length city-loc-192 city-loc-256) 14)
  ; 1256,1056 -> 1299,1224
  (road city-loc-257 city-loc-128)
  (= (road-length city-loc-257 city-loc-128) 18)
  ; 1299,1224 -> 1256,1056
  (road city-loc-128 city-loc-257)
  (= (road-length city-loc-128 city-loc-257) 18)
  ; 1256,1056 -> 1127,1228
  (road city-loc-257 city-loc-148)
  (= (road-length city-loc-257 city-loc-148) 22)
  ; 1127,1228 -> 1256,1056
  (road city-loc-148 city-loc-257)
  (= (road-length city-loc-148 city-loc-257) 22)
  ; 1256,1056 -> 1246,932
  (road city-loc-257 city-loc-251)
  (= (road-length city-loc-257 city-loc-251) 13)
  ; 1246,932 -> 1256,1056
  (road city-loc-251 city-loc-257)
  (= (road-length city-loc-251 city-loc-257) 13)
  ; 2796,2466 -> 2593,2525
  (road city-loc-258 city-loc-32)
  (= (road-length city-loc-258 city-loc-32) 22)
  ; 2593,2525 -> 2796,2466
  (road city-loc-32 city-loc-258)
  (= (road-length city-loc-32 city-loc-258) 22)
  ; 2796,2466 -> 2931,2466
  (road city-loc-258 city-loc-158)
  (= (road-length city-loc-258 city-loc-158) 14)
  ; 2931,2466 -> 2796,2466
  (road city-loc-158 city-loc-258)
  (= (road-length city-loc-158 city-loc-258) 14)
  ; 2796,2466 -> 2700,2631
  (road city-loc-258 city-loc-185)
  (= (road-length city-loc-258 city-loc-185) 20)
  ; 2700,2631 -> 2796,2466
  (road city-loc-185 city-loc-258)
  (= (road-length city-loc-185 city-loc-258) 20)
  ; 2796,2466 -> 2674,2437
  (road city-loc-258 city-loc-238)
  (= (road-length city-loc-258 city-loc-238) 13)
  ; 2674,2437 -> 2796,2466
  (road city-loc-238 city-loc-258)
  (= (road-length city-loc-238 city-loc-258) 13)
  ; 1113,1024 -> 1127,1228
  (road city-loc-259 city-loc-148)
  (= (road-length city-loc-259 city-loc-148) 21)
  ; 1127,1228 -> 1113,1024
  (road city-loc-148 city-loc-259)
  (= (road-length city-loc-148 city-loc-259) 21)
  ; 1113,1024 -> 1246,932
  (road city-loc-259 city-loc-251)
  (= (road-length city-loc-259 city-loc-251) 17)
  ; 1246,932 -> 1113,1024
  (road city-loc-251 city-loc-259)
  (= (road-length city-loc-251 city-loc-259) 17)
  ; 1113,1024 -> 1256,1056
  (road city-loc-259 city-loc-257)
  (= (road-length city-loc-259 city-loc-257) 15)
  ; 1256,1056 -> 1113,1024
  (road city-loc-257 city-loc-259)
  (= (road-length city-loc-257 city-loc-259) 15)
  ; 2692,1449 -> 2526,1309
  (road city-loc-260 city-loc-20)
  (= (road-length city-loc-260 city-loc-20) 22)
  ; 2526,1309 -> 2692,1449
  (road city-loc-20 city-loc-260)
  (= (road-length city-loc-20 city-loc-260) 22)
  ; 2692,1449 -> 2886,1397
  (road city-loc-260 city-loc-24)
  (= (road-length city-loc-260 city-loc-24) 21)
  ; 2886,1397 -> 2692,1449
  (road city-loc-24 city-loc-260)
  (= (road-length city-loc-24 city-loc-260) 21)
  ; 2692,1449 -> 2718,1591
  (road city-loc-260 city-loc-239)
  (= (road-length city-loc-260 city-loc-239) 15)
  ; 2718,1591 -> 2692,1449
  (road city-loc-239 city-loc-260)
  (= (road-length city-loc-239 city-loc-260) 15)
  ; 2801,1477 -> 2886,1397
  (road city-loc-261 city-loc-24)
  (= (road-length city-loc-261 city-loc-24) 12)
  ; 2886,1397 -> 2801,1477
  (road city-loc-24 city-loc-261)
  (= (road-length city-loc-24 city-loc-261) 12)
  ; 2801,1477 -> 2984,1456
  (road city-loc-261 city-loc-149)
  (= (road-length city-loc-261 city-loc-149) 19)
  ; 2984,1456 -> 2801,1477
  (road city-loc-149 city-loc-261)
  (= (road-length city-loc-149 city-loc-261) 19)
  ; 2801,1477 -> 2718,1591
  (road city-loc-261 city-loc-239)
  (= (road-length city-loc-261 city-loc-239) 15)
  ; 2718,1591 -> 2801,1477
  (road city-loc-239 city-loc-261)
  (= (road-length city-loc-239 city-loc-261) 15)
  ; 2801,1477 -> 2692,1449
  (road city-loc-261 city-loc-260)
  (= (road-length city-loc-261 city-loc-260) 12)
  ; 2692,1449 -> 2801,1477
  (road city-loc-260 city-loc-261)
  (= (road-length city-loc-260 city-loc-261) 12)
  ; 2761,3114 -> 2722,3320
  (road city-loc-262 city-loc-5)
  (= (road-length city-loc-262 city-loc-5) 21)
  ; 2722,3320 -> 2761,3114
  (road city-loc-5 city-loc-262)
  (= (road-length city-loc-5 city-loc-262) 21)
  ; 2761,3114 -> 2576,3090
  (road city-loc-262 city-loc-73)
  (= (road-length city-loc-262 city-loc-73) 19)
  ; 2576,3090 -> 2761,3114
  (road city-loc-73 city-loc-262)
  (= (road-length city-loc-73 city-loc-262) 19)
  ; 2761,3114 -> 2576,3232
  (road city-loc-262 city-loc-172)
  (= (road-length city-loc-262 city-loc-172) 22)
  ; 2576,3232 -> 2761,3114
  (road city-loc-172 city-loc-262)
  (= (road-length city-loc-172 city-loc-262) 22)
  ; 1428,2128 -> 1530,2323
  (road city-loc-263 city-loc-21)
  (= (road-length city-loc-263 city-loc-21) 22)
  ; 1530,2323 -> 1428,2128
  (road city-loc-21 city-loc-263)
  (= (road-length city-loc-21 city-loc-263) 22)
  ; 1428,2128 -> 1214,2084
  (road city-loc-263 city-loc-178)
  (= (road-length city-loc-263 city-loc-178) 22)
  ; 1214,2084 -> 1428,2128
  (road city-loc-178 city-loc-263)
  (= (road-length city-loc-178 city-loc-263) 22)
  ; 1428,2128 -> 1386,2259
  (road city-loc-263 city-loc-202)
  (= (road-length city-loc-263 city-loc-202) 14)
  ; 1386,2259 -> 1428,2128
  (road city-loc-202 city-loc-263)
  (= (road-length city-loc-202 city-loc-263) 14)
  ; 264,1796 -> 201,1973
  (road city-loc-264 city-loc-15)
  (= (road-length city-loc-264 city-loc-15) 19)
  ; 201,1973 -> 264,1796
  (road city-loc-15 city-loc-264)
  (= (road-length city-loc-15 city-loc-264) 19)
  ; 264,1796 -> 314,1670
  (road city-loc-264 city-loc-19)
  (= (road-length city-loc-264 city-loc-19) 14)
  ; 314,1670 -> 264,1796
  (road city-loc-19 city-loc-264)
  (= (road-length city-loc-19 city-loc-264) 14)
  ; 264,1796 -> 366,1870
  (road city-loc-264 city-loc-26)
  (= (road-length city-loc-264 city-loc-26) 13)
  ; 366,1870 -> 264,1796
  (road city-loc-26 city-loc-264)
  (= (road-length city-loc-26 city-loc-264) 13)
  ; 264,1796 -> 204,1713
  (road city-loc-264 city-loc-83)
  (= (road-length city-loc-264 city-loc-83) 11)
  ; 204,1713 -> 264,1796
  (road city-loc-83 city-loc-264)
  (= (road-length city-loc-83 city-loc-264) 11)
  ; 264,1796 -> 61,1833
  (road city-loc-264 city-loc-119)
  (= (road-length city-loc-264 city-loc-119) 21)
  ; 61,1833 -> 264,1796
  (road city-loc-119 city-loc-264)
  (= (road-length city-loc-119 city-loc-264) 21)
  ; 2778,1314 -> 2886,1397
  (road city-loc-265 city-loc-24)
  (= (road-length city-loc-265 city-loc-24) 14)
  ; 2886,1397 -> 2778,1314
  (road city-loc-24 city-loc-265)
  (= (road-length city-loc-24 city-loc-265) 14)
  ; 2778,1314 -> 2692,1449
  (road city-loc-265 city-loc-260)
  (= (road-length city-loc-265 city-loc-260) 16)
  ; 2692,1449 -> 2778,1314
  (road city-loc-260 city-loc-265)
  (= (road-length city-loc-260 city-loc-265) 16)
  ; 2778,1314 -> 2801,1477
  (road city-loc-265 city-loc-261)
  (= (road-length city-loc-265 city-loc-261) 17)
  ; 2801,1477 -> 2778,1314
  (road city-loc-261 city-loc-265)
  (= (road-length city-loc-261 city-loc-265) 17)
  ; 871,3322 -> 731,3202
  (road city-loc-266 city-loc-17)
  (= (road-length city-loc-266 city-loc-17) 19)
  ; 731,3202 -> 871,3322
  (road city-loc-17 city-loc-266)
  (= (road-length city-loc-17 city-loc-266) 19)
  ; 871,3322 -> 1022,3158
  (road city-loc-266 city-loc-41)
  (= (road-length city-loc-266 city-loc-41) 23)
  ; 1022,3158 -> 871,3322
  (road city-loc-41 city-loc-266)
  (= (road-length city-loc-41 city-loc-266) 23)
  ; 871,3322 -> 756,3329
  (road city-loc-266 city-loc-66)
  (= (road-length city-loc-266 city-loc-66) 12)
  ; 756,3329 -> 871,3322
  (road city-loc-66 city-loc-266)
  (= (road-length city-loc-66 city-loc-266) 12)
  ; 871,3322 -> 1068,3277
  (road city-loc-266 city-loc-139)
  (= (road-length city-loc-266 city-loc-139) 21)
  ; 1068,3277 -> 871,3322
  (road city-loc-139 city-loc-266)
  (= (road-length city-loc-139 city-loc-266) 21)
  ; 700,254 -> 633,441
  (road city-loc-267 city-loc-14)
  (= (road-length city-loc-267 city-loc-14) 20)
  ; 633,441 -> 700,254
  (road city-loc-14 city-loc-267)
  (= (road-length city-loc-14 city-loc-267) 20)
  ; 700,254 -> 907,305
  (road city-loc-267 city-loc-71)
  (= (road-length city-loc-267 city-loc-71) 22)
  ; 907,305 -> 700,254
  (road city-loc-71 city-loc-267)
  (= (road-length city-loc-71 city-loc-267) 22)
  ; 700,254 -> 483,218
  (road city-loc-267 city-loc-99)
  (= (road-length city-loc-267 city-loc-99) 22)
  ; 483,218 -> 700,254
  (road city-loc-99 city-loc-267)
  (= (road-length city-loc-99 city-loc-267) 22)
  ; 700,254 -> 590,300
  (road city-loc-267 city-loc-189)
  (= (road-length city-loc-267 city-loc-189) 12)
  ; 590,300 -> 700,254
  (road city-loc-189 city-loc-267)
  (= (road-length city-loc-189 city-loc-267) 12)
  ; 700,254 -> 747,52
  (road city-loc-267 city-loc-194)
  (= (road-length city-loc-267 city-loc-194) 21)
  ; 747,52 -> 700,254
  (road city-loc-194 city-loc-267)
  (= (road-length city-loc-194 city-loc-267) 21)
  ; 2243,43 -> 2121,142
  (road city-loc-268 city-loc-45)
  (= (road-length city-loc-268 city-loc-45) 16)
  ; 2121,142 -> 2243,43
  (road city-loc-45 city-loc-268)
  (= (road-length city-loc-45 city-loc-268) 16)
  ; 2671,785 -> 2665,605
  (road city-loc-269 city-loc-3)
  (= (road-length city-loc-269 city-loc-3) 18)
  ; 2665,605 -> 2671,785
  (road city-loc-3 city-loc-269)
  (= (road-length city-loc-3 city-loc-269) 18)
  ; 2671,785 -> 2831,676
  (road city-loc-269 city-loc-27)
  (= (road-length city-loc-269 city-loc-27) 20)
  ; 2831,676 -> 2671,785
  (road city-loc-27 city-loc-269)
  (= (road-length city-loc-27 city-loc-269) 20)
  ; 920,1148 -> 1127,1228
  (road city-loc-270 city-loc-148)
  (= (road-length city-loc-270 city-loc-148) 23)
  ; 1127,1228 -> 920,1148
  (road city-loc-148 city-loc-270)
  (= (road-length city-loc-148 city-loc-270) 23)
  ; 920,1148 -> 817,1204
  (road city-loc-270 city-loc-166)
  (= (road-length city-loc-270 city-loc-166) 12)
  ; 817,1204 -> 920,1148
  (road city-loc-166 city-loc-270)
  (= (road-length city-loc-166 city-loc-270) 12)
  ; 920,1148 -> 1040,1317
  (road city-loc-270 city-loc-184)
  (= (road-length city-loc-270 city-loc-184) 21)
  ; 1040,1317 -> 920,1148
  (road city-loc-184 city-loc-270)
  (= (road-length city-loc-184 city-loc-270) 21)
  ; 920,1148 -> 810,1332
  (road city-loc-270 city-loc-193)
  (= (road-length city-loc-270 city-loc-193) 22)
  ; 810,1332 -> 920,1148
  (road city-loc-193 city-loc-270)
  (= (road-length city-loc-193 city-loc-270) 22)
  ; 1100,2487 -> 979,2362
  (road city-loc-271 city-loc-190)
  (= (road-length city-loc-271 city-loc-190) 18)
  ; 979,2362 -> 1100,2487
  (road city-loc-190 city-loc-271)
  (= (road-length city-loc-190 city-loc-271) 18)
  ; 2932,87 -> 2766,16
  (road city-loc-272 city-loc-95)
  (= (road-length city-loc-272 city-loc-95) 19)
  ; 2766,16 -> 2932,87
  (road city-loc-95 city-loc-272)
  (= (road-length city-loc-95 city-loc-272) 19)
  ; 2932,87 -> 2821,261
  (road city-loc-272 city-loc-118)
  (= (road-length city-loc-272 city-loc-118) 21)
  ; 2821,261 -> 2932,87
  (road city-loc-118 city-loc-272)
  (= (road-length city-loc-118 city-loc-272) 21)
  ; 2932,87 -> 3023,32
  (road city-loc-272 city-loc-191)
  (= (road-length city-loc-272 city-loc-191) 11)
  ; 3023,32 -> 2932,87
  (road city-loc-191 city-loc-272)
  (= (road-length city-loc-191 city-loc-272) 11)
  ; 884,932 -> 734,918
  (road city-loc-273 city-loc-33)
  (= (road-length city-loc-273 city-loc-33) 16)
  ; 734,918 -> 884,932
  (road city-loc-33 city-loc-273)
  (= (road-length city-loc-33 city-loc-273) 16)
  ; 884,932 -> 920,1148
  (road city-loc-273 city-loc-270)
  (= (road-length city-loc-273 city-loc-270) 22)
  ; 920,1148 -> 884,932
  (road city-loc-270 city-loc-273)
  (= (road-length city-loc-270 city-loc-273) 22)
  ; 540,1530 -> 565,1399
  (road city-loc-274 city-loc-70)
  (= (road-length city-loc-274 city-loc-70) 14)
  ; 565,1399 -> 540,1530
  (road city-loc-70 city-loc-274)
  (= (road-length city-loc-70 city-loc-274) 14)
  ; 540,1530 -> 646,1489
  (road city-loc-274 city-loc-113)
  (= (road-length city-loc-274 city-loc-113) 12)
  ; 646,1489 -> 540,1530
  (road city-loc-113 city-loc-274)
  (= (road-length city-loc-113 city-loc-274) 12)
  ; 540,1530 -> 363,1548
  (road city-loc-274 city-loc-198)
  (= (road-length city-loc-274 city-loc-198) 18)
  ; 363,1548 -> 540,1530
  (road city-loc-198 city-loc-274)
  (= (road-length city-loc-198 city-loc-274) 18)
  ; 2893,2687 -> 2913,2896
  (road city-loc-275 city-loc-69)
  (= (road-length city-loc-275 city-loc-69) 21)
  ; 2913,2896 -> 2893,2687
  (road city-loc-69 city-loc-275)
  (= (road-length city-loc-69 city-loc-275) 21)
  ; 2893,2687 -> 2996,2794
  (road city-loc-275 city-loc-164)
  (= (road-length city-loc-275 city-loc-164) 15)
  ; 2996,2794 -> 2893,2687
  (road city-loc-164 city-loc-275)
  (= (road-length city-loc-164 city-loc-275) 15)
  ; 2893,2687 -> 2700,2631
  (road city-loc-275 city-loc-185)
  (= (road-length city-loc-275 city-loc-185) 21)
  ; 2700,2631 -> 2893,2687
  (road city-loc-185 city-loc-275)
  (= (road-length city-loc-185 city-loc-275) 21)
  ; 1640,2673 -> 1516,2564
  (road city-loc-276 city-loc-63)
  (= (road-length city-loc-276 city-loc-63) 17)
  ; 1516,2564 -> 1640,2673
  (road city-loc-63 city-loc-276)
  (= (road-length city-loc-63 city-loc-276) 17)
  ; 1640,2673 -> 1789,2658
  (road city-loc-276 city-loc-101)
  (= (road-length city-loc-276 city-loc-101) 15)
  ; 1789,2658 -> 1640,2673
  (road city-loc-101 city-loc-276)
  (= (road-length city-loc-101 city-loc-276) 15)
  ; 2924,198 -> 2821,261
  (road city-loc-277 city-loc-118)
  (= (road-length city-loc-277 city-loc-118) 13)
  ; 2821,261 -> 2924,198
  (road city-loc-118 city-loc-277)
  (= (road-length city-loc-118 city-loc-277) 13)
  ; 2924,198 -> 2982,367
  (road city-loc-277 city-loc-145)
  (= (road-length city-loc-277 city-loc-145) 18)
  ; 2982,367 -> 2924,198
  (road city-loc-145 city-loc-277)
  (= (road-length city-loc-145 city-loc-277) 18)
  ; 2924,198 -> 3023,32
  (road city-loc-277 city-loc-191)
  (= (road-length city-loc-277 city-loc-191) 20)
  ; 3023,32 -> 2924,198
  (road city-loc-191 city-loc-277)
  (= (road-length city-loc-191 city-loc-277) 20)
  ; 2924,198 -> 2932,87
  (road city-loc-277 city-loc-272)
  (= (road-length city-loc-277 city-loc-272) 12)
  ; 2932,87 -> 2924,198
  (road city-loc-272 city-loc-277)
  (= (road-length city-loc-272 city-loc-277) 12)
  ; 782,325 -> 633,441
  (road city-loc-278 city-loc-14)
  (= (road-length city-loc-278 city-loc-14) 19)
  ; 633,441 -> 782,325
  (road city-loc-14 city-loc-278)
  (= (road-length city-loc-14 city-loc-278) 19)
  ; 782,325 -> 907,305
  (road city-loc-278 city-loc-71)
  (= (road-length city-loc-278 city-loc-71) 13)
  ; 907,305 -> 782,325
  (road city-loc-71 city-loc-278)
  (= (road-length city-loc-71 city-loc-278) 13)
  ; 782,325 -> 872,501
  (road city-loc-278 city-loc-106)
  (= (road-length city-loc-278 city-loc-106) 20)
  ; 872,501 -> 782,325
  (road city-loc-106 city-loc-278)
  (= (road-length city-loc-106 city-loc-278) 20)
  ; 782,325 -> 590,300
  (road city-loc-278 city-loc-189)
  (= (road-length city-loc-278 city-loc-189) 20)
  ; 590,300 -> 782,325
  (road city-loc-189 city-loc-278)
  (= (road-length city-loc-189 city-loc-278) 20)
  ; 782,325 -> 700,254
  (road city-loc-278 city-loc-267)
  (= (road-length city-loc-278 city-loc-267) 11)
  ; 700,254 -> 782,325
  (road city-loc-267 city-loc-278)
  (= (road-length city-loc-267 city-loc-278) 11)
  ; 2380,2185 -> 2224,2069
  (road city-loc-279 city-loc-9)
  (= (road-length city-loc-279 city-loc-9) 20)
  ; 2224,2069 -> 2380,2185
  (road city-loc-9 city-loc-279)
  (= (road-length city-loc-9 city-loc-279) 20)
  ; 2380,2185 -> 2496,2060
  (road city-loc-279 city-loc-140)
  (= (road-length city-loc-279 city-loc-140) 18)
  ; 2496,2060 -> 2380,2185
  (road city-loc-140 city-loc-279)
  (= (road-length city-loc-140 city-loc-279) 18)
  ; 2380,2185 -> 2413,2307
  (road city-loc-279 city-loc-161)
  (= (road-length city-loc-279 city-loc-161) 13)
  ; 2413,2307 -> 2380,2185
  (road city-loc-161 city-loc-279)
  (= (road-length city-loc-161 city-loc-279) 13)
  ; 2384,1610 -> 2233,1612
  (road city-loc-280 city-loc-57)
  (= (road-length city-loc-280 city-loc-57) 16)
  ; 2233,1612 -> 2384,1610
  (road city-loc-57 city-loc-280)
  (= (road-length city-loc-57 city-loc-280) 16)
  ; 1671,510 -> 1746,657
  (road city-loc-281 city-loc-76)
  (= (road-length city-loc-281 city-loc-76) 17)
  ; 1746,657 -> 1671,510
  (road city-loc-76 city-loc-281)
  (= (road-length city-loc-76 city-loc-281) 17)
  ; 1671,510 -> 1635,644
  (road city-loc-281 city-loc-167)
  (= (road-length city-loc-281 city-loc-167) 14)
  ; 1635,644 -> 1671,510
  (road city-loc-167 city-loc-281)
  (= (road-length city-loc-167 city-loc-281) 14)
  ; 1671,510 -> 1841,496
  (road city-loc-281 city-loc-203)
  (= (road-length city-loc-281 city-loc-203) 18)
  ; 1841,496 -> 1671,510
  (road city-loc-203 city-loc-281)
  (= (road-length city-loc-203 city-loc-281) 18)
  ; 1671,510 -> 1505,400
  (road city-loc-281 city-loc-225)
  (= (road-length city-loc-281 city-loc-225) 20)
  ; 1505,400 -> 1671,510
  (road city-loc-225 city-loc-281)
  (= (road-length city-loc-225 city-loc-281) 20)
  ; 1671,510 -> 1752,405
  (road city-loc-281 city-loc-246)
  (= (road-length city-loc-281 city-loc-246) 14)
  ; 1752,405 -> 1671,510
  (road city-loc-246 city-loc-281)
  (= (road-length city-loc-246 city-loc-281) 14)
  ; 158,2075 -> 201,1973
  (road city-loc-282 city-loc-15)
  (= (road-length city-loc-282 city-loc-15) 12)
  ; 201,1973 -> 158,2075
  (road city-loc-15 city-loc-282)
  (= (road-length city-loc-15 city-loc-282) 12)
  ; 158,2075 -> 15,2041
  (road city-loc-282 city-loc-181)
  (= (road-length city-loc-282 city-loc-181) 15)
  ; 15,2041 -> 158,2075
  (road city-loc-181 city-loc-282)
  (= (road-length city-loc-181 city-loc-282) 15)
  ; 158,2075 -> 84,2210
  (road city-loc-282 city-loc-208)
  (= (road-length city-loc-282 city-loc-208) 16)
  ; 84,2210 -> 158,2075
  (road city-loc-208 city-loc-282)
  (= (road-length city-loc-208 city-loc-282) 16)
  ; 924,177 -> 907,305
  (road city-loc-283 city-loc-71)
  (= (road-length city-loc-283 city-loc-71) 13)
  ; 907,305 -> 924,177
  (road city-loc-71 city-loc-283)
  (= (road-length city-loc-71 city-loc-283) 13)
  ; 924,177 -> 747,52
  (road city-loc-283 city-loc-194)
  (= (road-length city-loc-283 city-loc-194) 22)
  ; 747,52 -> 924,177
  (road city-loc-194 city-loc-283)
  (= (road-length city-loc-194 city-loc-283) 22)
  ; 924,177 -> 782,325
  (road city-loc-283 city-loc-278)
  (= (road-length city-loc-283 city-loc-278) 21)
  ; 782,325 -> 924,177
  (road city-loc-278 city-loc-283)
  (= (road-length city-loc-278 city-loc-283) 21)
  ; 2313,3088 -> 2215,2963
  (road city-loc-284 city-loc-88)
  (= (road-length city-loc-284 city-loc-88) 16)
  ; 2215,2963 -> 2313,3088
  (road city-loc-88 city-loc-284)
  (= (road-length city-loc-88 city-loc-284) 16)
  ; 2313,3088 -> 2428,2938
  (road city-loc-284 city-loc-146)
  (= (road-length city-loc-284 city-loc-146) 19)
  ; 2428,2938 -> 2313,3088
  (road city-loc-146 city-loc-284)
  (= (road-length city-loc-146 city-loc-284) 19)
  ; 2313,3088 -> 2361,3273
  (road city-loc-284 city-loc-255)
  (= (road-length city-loc-284 city-loc-255) 20)
  ; 2361,3273 -> 2313,3088
  (road city-loc-255 city-loc-284)
  (= (road-length city-loc-255 city-loc-284) 20)
  ; 2905,2099 -> 2771,2019
  (road city-loc-285 city-loc-44)
  (= (road-length city-loc-285 city-loc-44) 16)
  ; 2771,2019 -> 2905,2099
  (road city-loc-44 city-loc-285)
  (= (road-length city-loc-44 city-loc-285) 16)
  ; 2905,2099 -> 3113,2129
  (road city-loc-285 city-loc-192)
  (= (road-length city-loc-285 city-loc-192) 21)
  ; 3113,2129 -> 2905,2099
  (road city-loc-192 city-loc-285)
  (= (road-length city-loc-192 city-loc-285) 21)
  ; 2905,2099 -> 2700,2131
  (road city-loc-285 city-loc-236)
  (= (road-length city-loc-285 city-loc-236) 21)
  ; 2700,2131 -> 2905,2099
  (road city-loc-236 city-loc-285)
  (= (road-length city-loc-236 city-loc-285) 21)
  ; 2905,2099 -> 3040,2247
  (road city-loc-285 city-loc-256)
  (= (road-length city-loc-285 city-loc-256) 20)
  ; 3040,2247 -> 2905,2099
  (road city-loc-256 city-loc-285)
  (= (road-length city-loc-256 city-loc-285) 20)
  ; 2528,1809 -> 2745,1832
  (road city-loc-286 city-loc-102)
  (= (road-length city-loc-286 city-loc-102) 22)
  ; 2745,1832 -> 2528,1809
  (road city-loc-102 city-loc-286)
  (= (road-length city-loc-102 city-loc-286) 22)
  ; 2528,1809 -> 2684,1740
  (road city-loc-286 city-loc-174)
  (= (road-length city-loc-286 city-loc-174) 18)
  ; 2684,1740 -> 2528,1809
  (road city-loc-174 city-loc-286)
  (= (road-length city-loc-174 city-loc-286) 18)
  ; 847,2891 -> 1022,2915
  (road city-loc-287 city-loc-160)
  (= (road-length city-loc-287 city-loc-160) 18)
  ; 1022,2915 -> 847,2891
  (road city-loc-160 city-loc-287)
  (= (road-length city-loc-160 city-loc-287) 18)
  ; 847,2891 -> 712,2858
  (road city-loc-287 city-loc-218)
  (= (road-length city-loc-287 city-loc-218) 14)
  ; 712,2858 -> 847,2891
  (road city-loc-218 city-loc-287)
  (= (road-length city-loc-218 city-loc-287) 14)
  ; 2315,1717 -> 2233,1612
  (road city-loc-288 city-loc-57)
  (= (road-length city-loc-288 city-loc-57) 14)
  ; 2233,1612 -> 2315,1717
  (road city-loc-57 city-loc-288)
  (= (road-length city-loc-57 city-loc-288) 14)
  ; 2315,1717 -> 2128,1692
  (road city-loc-288 city-loc-233)
  (= (road-length city-loc-288 city-loc-233) 19)
  ; 2128,1692 -> 2315,1717
  (road city-loc-233 city-loc-288)
  (= (road-length city-loc-233 city-loc-288) 19)
  ; 2315,1717 -> 2384,1610
  (road city-loc-288 city-loc-280)
  (= (road-length city-loc-288 city-loc-280) 13)
  ; 2384,1610 -> 2315,1717
  (road city-loc-280 city-loc-288)
  (= (road-length city-loc-280 city-loc-288) 13)
  ; 87,136 -> 153,281
  (road city-loc-289 city-loc-212)
  (= (road-length city-loc-289 city-loc-212) 16)
  ; 153,281 -> 87,136
  (road city-loc-212 city-loc-289)
  (= (road-length city-loc-212 city-loc-289) 16)
  ; 1225,2773 -> 1412,2780
  (road city-loc-290 city-loc-29)
  (= (road-length city-loc-290 city-loc-29) 19)
  ; 1412,2780 -> 1225,2773
  (road city-loc-29 city-loc-290)
  (= (road-length city-loc-29 city-loc-290) 19)
  ; 1225,2773 -> 1165,2972
  (road city-loc-290 city-loc-62)
  (= (road-length city-loc-290 city-loc-62) 21)
  ; 1165,2972 -> 1225,2773
  (road city-loc-62 city-loc-290)
  (= (road-length city-loc-62 city-loc-290) 21)
  ; 1225,2773 -> 1325,2664
  (road city-loc-290 city-loc-231)
  (= (road-length city-loc-290 city-loc-231) 15)
  ; 1325,2664 -> 1225,2773
  (road city-loc-231 city-loc-290)
  (= (road-length city-loc-231 city-loc-290) 15)
  ; 1225,2773 -> 1082,2799
  (road city-loc-290 city-loc-235)
  (= (road-length city-loc-290 city-loc-235) 15)
  ; 1082,2799 -> 1225,2773
  (road city-loc-235 city-loc-290)
  (= (road-length city-loc-235 city-loc-290) 15)
  ; 14,2721 -> 197,2665
  (road city-loc-291 city-loc-204)
  (= (road-length city-loc-291 city-loc-204) 20)
  ; 197,2665 -> 14,2721
  (road city-loc-204 city-loc-291)
  (= (road-length city-loc-204 city-loc-291) 20)
  ; 14,2721 -> 118,2836
  (road city-loc-291 city-loc-216)
  (= (road-length city-loc-291 city-loc-216) 16)
  ; 118,2836 -> 14,2721
  (road city-loc-216 city-loc-291)
  (= (road-length city-loc-216 city-loc-291) 16)
  ; 1901,2534 -> 1907,2363
  (road city-loc-292 city-loc-51)
  (= (road-length city-loc-292 city-loc-51) 18)
  ; 1907,2363 -> 1901,2534
  (road city-loc-51 city-loc-292)
  (= (road-length city-loc-51 city-loc-292) 18)
  ; 1901,2534 -> 1789,2658
  (road city-loc-292 city-loc-101)
  (= (road-length city-loc-292 city-loc-101) 17)
  ; 1789,2658 -> 1901,2534
  (road city-loc-101 city-loc-292)
  (= (road-length city-loc-101 city-loc-292) 17)
  ; 1901,2534 -> 1936,2729
  (road city-loc-292 city-loc-105)
  (= (road-length city-loc-292 city-loc-105) 20)
  ; 1936,2729 -> 1901,2534
  (road city-loc-105 city-loc-292)
  (= (road-length city-loc-105 city-loc-292) 20)
  ; 1901,2534 -> 2048,2624
  (road city-loc-292 city-loc-142)
  (= (road-length city-loc-292 city-loc-142) 18)
  ; 2048,2624 -> 1901,2534
  (road city-loc-142 city-loc-292)
  (= (road-length city-loc-142 city-loc-292) 18)
  ; 1901,2534 -> 1805,2487
  (road city-loc-292 city-loc-163)
  (= (road-length city-loc-292 city-loc-163) 11)
  ; 1805,2487 -> 1901,2534
  (road city-loc-163 city-loc-292)
  (= (road-length city-loc-163 city-loc-292) 11)
  ; 856,832 -> 734,918
  (road city-loc-293 city-loc-33)
  (= (road-length city-loc-293 city-loc-33) 15)
  ; 734,918 -> 856,832
  (road city-loc-33 city-loc-293)
  (= (road-length city-loc-33 city-loc-293) 15)
  ; 856,832 -> 884,932
  (road city-loc-293 city-loc-273)
  (= (road-length city-loc-293 city-loc-273) 11)
  ; 884,932 -> 856,832
  (road city-loc-273 city-loc-293)
  (= (road-length city-loc-273 city-loc-293) 11)
  ; 2260,597 -> 2354,527
  (road city-loc-294 city-loc-53)
  (= (road-length city-loc-294 city-loc-53) 12)
  ; 2354,527 -> 2260,597
  (road city-loc-53 city-loc-294)
  (= (road-length city-loc-53 city-loc-294) 12)
  ; 2260,597 -> 2089,527
  (road city-loc-294 city-loc-186)
  (= (road-length city-loc-294 city-loc-186) 19)
  ; 2089,527 -> 2260,597
  (road city-loc-186 city-loc-294)
  (= (road-length city-loc-186 city-loc-294) 19)
  ; 734,2077 -> 643,1932
  (road city-loc-295 city-loc-114)
  (= (road-length city-loc-295 city-loc-114) 18)
  ; 643,1932 -> 734,2077
  (road city-loc-114 city-loc-295)
  (= (road-length city-loc-114 city-loc-295) 18)
  ; 1735,2892 -> 1868,2846
  (road city-loc-296 city-loc-46)
  (= (road-length city-loc-296 city-loc-46) 15)
  ; 1868,2846 -> 1735,2892
  (road city-loc-46 city-loc-296)
  (= (road-length city-loc-46 city-loc-296) 15)
  ; 602,132 -> 483,218
  (road city-loc-297 city-loc-99)
  (= (road-length city-loc-297 city-loc-99) 15)
  ; 483,218 -> 602,132
  (road city-loc-99 city-loc-297)
  (= (road-length city-loc-99 city-loc-297) 15)
  ; 602,132 -> 590,300
  (road city-loc-297 city-loc-189)
  (= (road-length city-loc-297 city-loc-189) 17)
  ; 590,300 -> 602,132
  (road city-loc-189 city-loc-297)
  (= (road-length city-loc-189 city-loc-297) 17)
  ; 602,132 -> 747,52
  (road city-loc-297 city-loc-194)
  (= (road-length city-loc-297 city-loc-194) 17)
  ; 747,52 -> 602,132
  (road city-loc-194 city-loc-297)
  (= (road-length city-loc-194 city-loc-297) 17)
  ; 602,132 -> 700,254
  (road city-loc-297 city-loc-267)
  (= (road-length city-loc-297 city-loc-267) 16)
  ; 700,254 -> 602,132
  (road city-loc-267 city-loc-297)
  (= (road-length city-loc-267 city-loc-297) 16)
  ; 1289,70 -> 1123,8
  (road city-loc-298 city-loc-134)
  (= (road-length city-loc-298 city-loc-134) 18)
  ; 1123,8 -> 1289,70
  (road city-loc-134 city-loc-298)
  (= (road-length city-loc-134 city-loc-298) 18)
  ; 1289,70 -> 1309,287
  (road city-loc-298 city-loc-247)
  (= (road-length city-loc-298 city-loc-247) 22)
  ; 1309,287 -> 1289,70
  (road city-loc-247 city-loc-298)
  (= (road-length city-loc-247 city-loc-298) 22)
  ; 3084,176 -> 3239,242
  (road city-loc-299 city-loc-35)
  (= (road-length city-loc-299 city-loc-35) 17)
  ; 3239,242 -> 3084,176
  (road city-loc-35 city-loc-299)
  (= (road-length city-loc-35 city-loc-299) 17)
  ; 3084,176 -> 3117,325
  (road city-loc-299 city-loc-38)
  (= (road-length city-loc-299 city-loc-38) 16)
  ; 3117,325 -> 3084,176
  (road city-loc-38 city-loc-299)
  (= (road-length city-loc-38 city-loc-299) 16)
  ; 3084,176 -> 2982,367
  (road city-loc-299 city-loc-145)
  (= (road-length city-loc-299 city-loc-145) 22)
  ; 2982,367 -> 3084,176
  (road city-loc-145 city-loc-299)
  (= (road-length city-loc-145 city-loc-299) 22)
  ; 3084,176 -> 3023,32
  (road city-loc-299 city-loc-191)
  (= (road-length city-loc-299 city-loc-191) 16)
  ; 3023,32 -> 3084,176
  (road city-loc-191 city-loc-299)
  (= (road-length city-loc-191 city-loc-299) 16)
  ; 3084,176 -> 3247,108
  (road city-loc-299 city-loc-234)
  (= (road-length city-loc-299 city-loc-234) 18)
  ; 3247,108 -> 3084,176
  (road city-loc-234 city-loc-299)
  (= (road-length city-loc-234 city-loc-299) 18)
  ; 3084,176 -> 2932,87
  (road city-loc-299 city-loc-272)
  (= (road-length city-loc-299 city-loc-272) 18)
  ; 2932,87 -> 3084,176
  (road city-loc-272 city-loc-299)
  (= (road-length city-loc-272 city-loc-299) 18)
  ; 3084,176 -> 2924,198
  (road city-loc-299 city-loc-277)
  (= (road-length city-loc-299 city-loc-277) 17)
  ; 2924,198 -> 3084,176
  (road city-loc-277 city-loc-299)
  (= (road-length city-loc-277 city-loc-299) 17)
  ; 2277,3219 -> 2128,3371
  (road city-loc-300 city-loc-112)
  (= (road-length city-loc-300 city-loc-112) 22)
  ; 2128,3371 -> 2277,3219
  (road city-loc-112 city-loc-300)
  (= (road-length city-loc-112 city-loc-300) 22)
  ; 2277,3219 -> 2361,3273
  (road city-loc-300 city-loc-255)
  (= (road-length city-loc-300 city-loc-255) 10)
  ; 2361,3273 -> 2277,3219
  (road city-loc-255 city-loc-300)
  (= (road-length city-loc-255 city-loc-300) 10)
  ; 2277,3219 -> 2313,3088
  (road city-loc-300 city-loc-284)
  (= (road-length city-loc-300 city-loc-284) 14)
  ; 2313,3088 -> 2277,3219
  (road city-loc-284 city-loc-300)
  (= (road-length city-loc-284 city-loc-300) 14)
  ; 2221,3314 -> 2128,3371
  (road city-loc-301 city-loc-112)
  (= (road-length city-loc-301 city-loc-112) 11)
  ; 2128,3371 -> 2221,3314
  (road city-loc-112 city-loc-301)
  (= (road-length city-loc-112 city-loc-301) 11)
  ; 2221,3314 -> 2361,3273
  (road city-loc-301 city-loc-255)
  (= (road-length city-loc-301 city-loc-255) 15)
  ; 2361,3273 -> 2221,3314
  (road city-loc-255 city-loc-301)
  (= (road-length city-loc-255 city-loc-301) 15)
  ; 2221,3314 -> 2277,3219
  (road city-loc-301 city-loc-300)
  (= (road-length city-loc-301 city-loc-300) 11)
  ; 2277,3219 -> 2221,3314
  (road city-loc-300 city-loc-301)
  (= (road-length city-loc-300 city-loc-301) 11)
  ; 241,2524 -> 370,2588
  (road city-loc-302 city-loc-92)
  (= (road-length city-loc-302 city-loc-92) 15)
  ; 370,2588 -> 241,2524
  (road city-loc-92 city-loc-302)
  (= (road-length city-loc-92 city-loc-302) 15)
  ; 241,2524 -> 215,2364
  (road city-loc-302 city-loc-199)
  (= (road-length city-loc-302 city-loc-199) 17)
  ; 215,2364 -> 241,2524
  (road city-loc-199 city-loc-302)
  (= (road-length city-loc-199 city-loc-302) 17)
  ; 241,2524 -> 320,2439
  (road city-loc-302 city-loc-201)
  (= (road-length city-loc-302 city-loc-201) 12)
  ; 320,2439 -> 241,2524
  (road city-loc-201 city-loc-302)
  (= (road-length city-loc-201 city-loc-302) 12)
  ; 241,2524 -> 197,2665
  (road city-loc-302 city-loc-204)
  (= (road-length city-loc-302 city-loc-204) 15)
  ; 197,2665 -> 241,2524
  (road city-loc-204 city-loc-302)
  (= (road-length city-loc-204 city-loc-302) 15)
  ; 3068,3045 -> 3268,2991
  (road city-loc-303 city-loc-28)
  (= (road-length city-loc-303 city-loc-28) 21)
  ; 3268,2991 -> 3068,3045
  (road city-loc-28 city-loc-303)
  (= (road-length city-loc-28 city-loc-303) 21)
  ; 3068,3045 -> 2913,2896
  (road city-loc-303 city-loc-69)
  (= (road-length city-loc-303 city-loc-69) 22)
  ; 2913,2896 -> 3068,3045
  (road city-loc-69 city-loc-303)
  (= (road-length city-loc-69 city-loc-303) 22)
  ; 2627,202 -> 2557,312
  (road city-loc-304 city-loc-34)
  (= (road-length city-loc-304 city-loc-34) 13)
  ; 2557,312 -> 2627,202
  (road city-loc-34 city-loc-304)
  (= (road-length city-loc-34 city-loc-304) 13)
  ; 2627,202 -> 2711,128
  (road city-loc-304 city-loc-36)
  (= (road-length city-loc-304 city-loc-36) 12)
  ; 2711,128 -> 2627,202
  (road city-loc-36 city-loc-304)
  (= (road-length city-loc-36 city-loc-304) 12)
  ; 2627,202 -> 2821,261
  (road city-loc-304 city-loc-118)
  (= (road-length city-loc-304 city-loc-118) 21)
  ; 2821,261 -> 2627,202
  (road city-loc-118 city-loc-304)
  (= (road-length city-loc-118 city-loc-304) 21)
  ; 2817,1195 -> 2886,1397
  (road city-loc-305 city-loc-24)
  (= (road-length city-loc-305 city-loc-24) 22)
  ; 2886,1397 -> 2817,1195
  (road city-loc-24 city-loc-305)
  (= (road-length city-loc-24 city-loc-305) 22)
  ; 2817,1195 -> 2948,1159
  (road city-loc-305 city-loc-98)
  (= (road-length city-loc-305 city-loc-98) 14)
  ; 2948,1159 -> 2817,1195
  (road city-loc-98 city-loc-305)
  (= (road-length city-loc-98 city-loc-305) 14)
  ; 2817,1195 -> 2618,1107
  (road city-loc-305 city-loc-211)
  (= (road-length city-loc-305 city-loc-211) 22)
  ; 2618,1107 -> 2817,1195
  (road city-loc-211 city-loc-305)
  (= (road-length city-loc-211 city-loc-305) 22)
  ; 2817,1195 -> 2772,1074
  (road city-loc-305 city-loc-222)
  (= (road-length city-loc-305 city-loc-222) 13)
  ; 2772,1074 -> 2817,1195
  (road city-loc-222 city-loc-305)
  (= (road-length city-loc-222 city-loc-305) 13)
  ; 2817,1195 -> 2778,1314
  (road city-loc-305 city-loc-265)
  (= (road-length city-loc-305 city-loc-265) 13)
  ; 2778,1314 -> 2817,1195
  (road city-loc-265 city-loc-305)
  (= (road-length city-loc-265 city-loc-305) 13)
  ; 3150,3227 -> 3326,3354
  (road city-loc-306 city-loc-214)
  (= (road-length city-loc-306 city-loc-214) 22)
  ; 3326,3354 -> 3150,3227
  (road city-loc-214 city-loc-306)
  (= (road-length city-loc-214 city-loc-306) 22)
  ; 3150,3227 -> 3148,3337
  (road city-loc-306 city-loc-241)
  (= (road-length city-loc-306 city-loc-241) 11)
  ; 3148,3337 -> 3150,3227
  (road city-loc-241 city-loc-306)
  (= (road-length city-loc-241 city-loc-306) 11)
  ; 3150,3227 -> 3068,3045
  (road city-loc-306 city-loc-303)
  (= (road-length city-loc-306 city-loc-303) 20)
  ; 3068,3045 -> 3150,3227
  (road city-loc-303 city-loc-306)
  (= (road-length city-loc-303 city-loc-306) 20)
  ; 2143,3192 -> 1998,3065
  (road city-loc-307 city-loc-25)
  (= (road-length city-loc-307 city-loc-25) 20)
  ; 1998,3065 -> 2143,3192
  (road city-loc-25 city-loc-307)
  (= (road-length city-loc-25 city-loc-307) 20)
  ; 2143,3192 -> 2128,3371
  (road city-loc-307 city-loc-112)
  (= (road-length city-loc-307 city-loc-112) 18)
  ; 2128,3371 -> 2143,3192
  (road city-loc-112 city-loc-307)
  (= (road-length city-loc-112 city-loc-307) 18)
  ; 2143,3192 -> 2005,3198
  (road city-loc-307 city-loc-123)
  (= (road-length city-loc-307 city-loc-123) 14)
  ; 2005,3198 -> 2143,3192
  (road city-loc-123 city-loc-307)
  (= (road-length city-loc-123 city-loc-307) 14)
  ; 2143,3192 -> 2313,3088
  (road city-loc-307 city-loc-284)
  (= (road-length city-loc-307 city-loc-284) 20)
  ; 2313,3088 -> 2143,3192
  (road city-loc-284 city-loc-307)
  (= (road-length city-loc-284 city-loc-307) 20)
  ; 2143,3192 -> 2277,3219
  (road city-loc-307 city-loc-300)
  (= (road-length city-loc-307 city-loc-300) 14)
  ; 2277,3219 -> 2143,3192
  (road city-loc-300 city-loc-307)
  (= (road-length city-loc-300 city-loc-307) 14)
  ; 2143,3192 -> 2221,3314
  (road city-loc-307 city-loc-301)
  (= (road-length city-loc-307 city-loc-301) 15)
  ; 2221,3314 -> 2143,3192
  (road city-loc-301 city-loc-307)
  (= (road-length city-loc-301 city-loc-307) 15)
  ; 2872,3010 -> 2913,2896
  (road city-loc-308 city-loc-69)
  (= (road-length city-loc-308 city-loc-69) 13)
  ; 2913,2896 -> 2872,3010
  (road city-loc-69 city-loc-308)
  (= (road-length city-loc-69 city-loc-308) 13)
  ; 2872,3010 -> 2743,2871
  (road city-loc-308 city-loc-240)
  (= (road-length city-loc-308 city-loc-240) 19)
  ; 2743,2871 -> 2872,3010
  (road city-loc-240 city-loc-308)
  (= (road-length city-loc-240 city-loc-308) 19)
  ; 2872,3010 -> 2761,3114
  (road city-loc-308 city-loc-262)
  (= (road-length city-loc-308 city-loc-262) 16)
  ; 2761,3114 -> 2872,3010
  (road city-loc-262 city-loc-308)
  (= (road-length city-loc-262 city-loc-308) 16)
  ; 2872,3010 -> 3068,3045
  (road city-loc-308 city-loc-303)
  (= (road-length city-loc-308 city-loc-303) 20)
  ; 3068,3045 -> 2872,3010
  (road city-loc-303 city-loc-308)
  (= (road-length city-loc-303 city-loc-308) 20)
  ; 2303,2255 -> 2123,2146
  (road city-loc-309 city-loc-7)
  (= (road-length city-loc-309 city-loc-7) 21)
  ; 2123,2146 -> 2303,2255
  (road city-loc-7 city-loc-309)
  (= (road-length city-loc-7 city-loc-309) 21)
  ; 2303,2255 -> 2224,2069
  (road city-loc-309 city-loc-9)
  (= (road-length city-loc-309 city-loc-9) 21)
  ; 2224,2069 -> 2303,2255
  (road city-loc-9 city-loc-309)
  (= (road-length city-loc-9 city-loc-309) 21)
  ; 2303,2255 -> 2413,2307
  (road city-loc-309 city-loc-161)
  (= (road-length city-loc-309 city-loc-161) 13)
  ; 2413,2307 -> 2303,2255
  (road city-loc-161 city-loc-309)
  (= (road-length city-loc-161 city-loc-309) 13)
  ; 2303,2255 -> 2380,2185
  (road city-loc-309 city-loc-279)
  (= (road-length city-loc-309 city-loc-279) 11)
  ; 2380,2185 -> 2303,2255
  (road city-loc-279 city-loc-309)
  (= (road-length city-loc-279 city-loc-309) 11)
  ; 557,1789 -> 366,1870
  (road city-loc-310 city-loc-26)
  (= (road-length city-loc-310 city-loc-26) 21)
  ; 366,1870 -> 557,1789
  (road city-loc-26 city-loc-310)
  (= (road-length city-loc-26 city-loc-310) 21)
  ; 557,1789 -> 643,1932
  (road city-loc-310 city-loc-114)
  (= (road-length city-loc-310 city-loc-114) 17)
  ; 643,1932 -> 557,1789
  (road city-loc-114 city-loc-310)
  (= (road-length city-loc-114 city-loc-310) 17)
  ; 597,2501 -> 643,2339
  (road city-loc-311 city-loc-97)
  (= (road-length city-loc-311 city-loc-97) 17)
  ; 643,2339 -> 597,2501
  (road city-loc-97 city-loc-311)
  (= (road-length city-loc-97 city-loc-311) 17)
  ; 597,2501 -> 468,2518
  (road city-loc-311 city-loc-129)
  (= (road-length city-loc-311 city-loc-129) 13)
  ; 468,2518 -> 597,2501
  (road city-loc-129 city-loc-311)
  (= (road-length city-loc-129 city-loc-311) 13)
  ; 597,2501 -> 542,2651
  (road city-loc-311 city-loc-138)
  (= (road-length city-loc-311 city-loc-138) 16)
  ; 542,2651 -> 597,2501
  (road city-loc-138 city-loc-311)
  (= (road-length city-loc-138 city-loc-311) 16)
  ; 597,2501 -> 626,2722
  (road city-loc-311 city-loc-159)
  (= (road-length city-loc-311 city-loc-159) 23)
  ; 626,2722 -> 597,2501
  (road city-loc-159 city-loc-311)
  (= (road-length city-loc-159 city-loc-311) 23)
  ; 477,890 -> 439,998
  (road city-loc-312 city-loc-93)
  (= (road-length city-loc-312 city-loc-93) 12)
  ; 439,998 -> 477,890
  (road city-loc-93 city-loc-312)
  (= (road-length city-loc-93 city-loc-312) 12)
  ; 477,890 -> 315,832
  (road city-loc-312 city-loc-137)
  (= (road-length city-loc-312 city-loc-137) 18)
  ; 315,832 -> 477,890
  (road city-loc-137 city-loc-312)
  (= (road-length city-loc-137 city-loc-312) 18)
  ; 477,890 -> 640,770
  (road city-loc-312 city-loc-157)
  (= (road-length city-loc-312 city-loc-157) 21)
  ; 640,770 -> 477,890
  (road city-loc-157 city-loc-312)
  (= (road-length city-loc-157 city-loc-312) 21)
  ; 2092,2867 -> 1998,3065
  (road city-loc-313 city-loc-25)
  (= (road-length city-loc-313 city-loc-25) 22)
  ; 1998,3065 -> 2092,2867
  (road city-loc-25 city-loc-313)
  (= (road-length city-loc-25 city-loc-313) 22)
  ; 2092,2867 -> 2167,2700
  (road city-loc-313 city-loc-43)
  (= (road-length city-loc-313 city-loc-43) 19)
  ; 2167,2700 -> 2092,2867
  (road city-loc-43 city-loc-313)
  (= (road-length city-loc-43 city-loc-313) 19)
  ; 2092,2867 -> 2215,2963
  (road city-loc-313 city-loc-88)
  (= (road-length city-loc-313 city-loc-88) 16)
  ; 2215,2963 -> 2092,2867
  (road city-loc-88 city-loc-313)
  (= (road-length city-loc-88 city-loc-313) 16)
  ; 2092,2867 -> 1936,2729
  (road city-loc-313 city-loc-105)
  (= (road-length city-loc-313 city-loc-105) 21)
  ; 1936,2729 -> 2092,2867
  (road city-loc-105 city-loc-313)
  (= (road-length city-loc-105 city-loc-313) 21)
  ; 1592,786 -> 1746,657
  (road city-loc-314 city-loc-76)
  (= (road-length city-loc-314 city-loc-76) 21)
  ; 1746,657 -> 1592,786
  (road city-loc-76 city-loc-314)
  (= (road-length city-loc-76 city-loc-314) 21)
  ; 1592,786 -> 1573,966
  (road city-loc-314 city-loc-80)
  (= (road-length city-loc-314 city-loc-80) 19)
  ; 1573,966 -> 1592,786
  (road city-loc-80 city-loc-314)
  (= (road-length city-loc-80 city-loc-314) 19)
  ; 1592,786 -> 1390,780
  (road city-loc-314 city-loc-143)
  (= (road-length city-loc-314 city-loc-143) 21)
  ; 1390,780 -> 1592,786
  (road city-loc-143 city-loc-314)
  (= (road-length city-loc-143 city-loc-314) 21)
  ; 1592,786 -> 1707,908
  (road city-loc-314 city-loc-153)
  (= (road-length city-loc-314 city-loc-153) 17)
  ; 1707,908 -> 1592,786
  (road city-loc-153 city-loc-314)
  (= (road-length city-loc-153 city-loc-314) 17)
  ; 1592,786 -> 1635,644
  (road city-loc-314 city-loc-167)
  (= (road-length city-loc-314 city-loc-167) 15)
  ; 1635,644 -> 1592,786
  (road city-loc-167 city-loc-314)
  (= (road-length city-loc-167 city-loc-314) 15)
  ; 896,2177 -> 1107,2111
  (road city-loc-315 city-loc-2)
  (= (road-length city-loc-315 city-loc-2) 23)
  ; 1107,2111 -> 896,2177
  (road city-loc-2 city-loc-315)
  (= (road-length city-loc-2 city-loc-315) 23)
  ; 896,2177 -> 979,2362
  (road city-loc-315 city-loc-190)
  (= (road-length city-loc-315 city-loc-190) 21)
  ; 979,2362 -> 896,2177
  (road city-loc-190 city-loc-315)
  (= (road-length city-loc-190 city-loc-315) 21)
  ; 896,2177 -> 734,2077
  (road city-loc-315 city-loc-295)
  (= (road-length city-loc-315 city-loc-295) 19)
  ; 734,2077 -> 896,2177
  (road city-loc-295 city-loc-315)
  (= (road-length city-loc-295 city-loc-315) 19)
  ; 2564,19 -> 2711,128
  (road city-loc-316 city-loc-36)
  (= (road-length city-loc-316 city-loc-36) 19)
  ; 2711,128 -> 2564,19
  (road city-loc-36 city-loc-316)
  (= (road-length city-loc-36 city-loc-316) 19)
  ; 2564,19 -> 2766,16
  (road city-loc-316 city-loc-95)
  (= (road-length city-loc-316 city-loc-95) 21)
  ; 2766,16 -> 2564,19
  (road city-loc-95 city-loc-316)
  (= (road-length city-loc-95 city-loc-316) 21)
  ; 2564,19 -> 2627,202
  (road city-loc-316 city-loc-304)
  (= (road-length city-loc-316 city-loc-304) 20)
  ; 2627,202 -> 2564,19
  (road city-loc-304 city-loc-316)
  (= (road-length city-loc-304 city-loc-316) 20)
  ; 1052,608 -> 1259,692
  (road city-loc-317 city-loc-68)
  (= (road-length city-loc-317 city-loc-68) 23)
  ; 1259,692 -> 1052,608
  (road city-loc-68 city-loc-317)
  (= (road-length city-loc-68 city-loc-317) 23)
  ; 1052,608 -> 872,501
  (road city-loc-317 city-loc-106)
  (= (road-length city-loc-317 city-loc-106) 21)
  ; 872,501 -> 1052,608
  (road city-loc-106 city-loc-317)
  (= (road-length city-loc-106 city-loc-317) 21)
  ; 1052,608 -> 999,513
  (road city-loc-317 city-loc-136)
  (= (road-length city-loc-317 city-loc-136) 11)
  ; 999,513 -> 1052,608
  (road city-loc-136 city-loc-317)
  (= (road-length city-loc-136 city-loc-317) 11)
  ; 1052,608 -> 927,620
  (road city-loc-317 city-loc-244)
  (= (road-length city-loc-317 city-loc-244) 13)
  ; 927,620 -> 1052,608
  (road city-loc-244 city-loc-317)
  (= (road-length city-loc-244 city-loc-317) 13)
  ; 527,739 -> 640,770
  (road city-loc-318 city-loc-157)
  (= (road-length city-loc-318 city-loc-157) 12)
  ; 640,770 -> 527,739
  (road city-loc-157 city-loc-318)
  (= (road-length city-loc-157 city-loc-318) 12)
  ; 527,739 -> 477,890
  (road city-loc-318 city-loc-312)
  (= (road-length city-loc-318 city-loc-312) 16)
  ; 477,890 -> 527,739
  (road city-loc-312 city-loc-318)
  (= (road-length city-loc-312 city-loc-318) 16)
  ; 688,1191 -> 610,1094
  (road city-loc-319 city-loc-116)
  (= (road-length city-loc-319 city-loc-116) 13)
  ; 610,1094 -> 688,1191
  (road city-loc-116 city-loc-319)
  (= (road-length city-loc-116 city-loc-319) 13)
  ; 688,1191 -> 817,1204
  (road city-loc-319 city-loc-166)
  (= (road-length city-loc-319 city-loc-166) 13)
  ; 817,1204 -> 688,1191
  (road city-loc-166 city-loc-319)
  (= (road-length city-loc-166 city-loc-319) 13)
  ; 688,1191 -> 476,1204
  (road city-loc-319 city-loc-176)
  (= (road-length city-loc-319 city-loc-176) 22)
  ; 476,1204 -> 688,1191
  (road city-loc-176 city-loc-319)
  (= (road-length city-loc-176 city-loc-319) 22)
  ; 688,1191 -> 810,1332
  (road city-loc-319 city-loc-193)
  (= (road-length city-loc-319 city-loc-193) 19)
  ; 810,1332 -> 688,1191
  (road city-loc-193 city-loc-319)
  (= (road-length city-loc-193 city-loc-319) 19)
  ; 2999,561 -> 2831,676
  (road city-loc-320 city-loc-27)
  (= (road-length city-loc-320 city-loc-27) 21)
  ; 2831,676 -> 2999,561
  (road city-loc-27 city-loc-320)
  (= (road-length city-loc-27 city-loc-320) 21)
  ; 2999,561 -> 2982,367
  (road city-loc-320 city-loc-145)
  (= (road-length city-loc-320 city-loc-145) 20)
  ; 2982,367 -> 2999,561
  (road city-loc-145 city-loc-320)
  (= (road-length city-loc-145 city-loc-320) 20)
  ; 2999,561 -> 3071,636
  (road city-loc-320 city-loc-171)
  (= (road-length city-loc-320 city-loc-171) 11)
  ; 3071,636 -> 2999,561
  (road city-loc-171 city-loc-320)
  (= (road-length city-loc-171 city-loc-320) 11)
  ; 2999,561 -> 2947,765
  (road city-loc-320 city-loc-205)
  (= (road-length city-loc-320 city-loc-205) 22)
  ; 2947,765 -> 2999,561
  (road city-loc-205 city-loc-320)
  (= (road-length city-loc-205 city-loc-320) 22)
  ; 741,2479 -> 865,2537
  (road city-loc-321 city-loc-85)
  (= (road-length city-loc-321 city-loc-85) 14)
  ; 865,2537 -> 741,2479
  (road city-loc-85 city-loc-321)
  (= (road-length city-loc-85 city-loc-321) 14)
  ; 741,2479 -> 643,2339
  (road city-loc-321 city-loc-97)
  (= (road-length city-loc-321 city-loc-97) 18)
  ; 643,2339 -> 741,2479
  (road city-loc-97 city-loc-321)
  (= (road-length city-loc-97 city-loc-321) 18)
  ; 741,2479 -> 597,2501
  (road city-loc-321 city-loc-311)
  (= (road-length city-loc-321 city-loc-311) 15)
  ; 597,2501 -> 741,2479
  (road city-loc-311 city-loc-321)
  (= (road-length city-loc-311 city-loc-321) 15)
  ; 2358,264 -> 2557,312
  (road city-loc-322 city-loc-34)
  (= (road-length city-loc-322 city-loc-34) 21)
  ; 2557,312 -> 2358,264
  (road city-loc-34 city-loc-322)
  (= (road-length city-loc-34 city-loc-322) 21)
  ; 2358,264 -> 2244,372
  (road city-loc-322 city-loc-50)
  (= (road-length city-loc-322 city-loc-50) 16)
  ; 2244,372 -> 2358,264
  (road city-loc-50 city-loc-322)
  (= (road-length city-loc-50 city-loc-322) 16)
  ; 793,425 -> 633,441
  (road city-loc-323 city-loc-14)
  (= (road-length city-loc-323 city-loc-14) 17)
  ; 633,441 -> 793,425
  (road city-loc-14 city-loc-323)
  (= (road-length city-loc-14 city-loc-323) 17)
  ; 793,425 -> 907,305
  (road city-loc-323 city-loc-71)
  (= (road-length city-loc-323 city-loc-71) 17)
  ; 907,305 -> 793,425
  (road city-loc-71 city-loc-323)
  (= (road-length city-loc-71 city-loc-323) 17)
  ; 793,425 -> 872,501
  (road city-loc-323 city-loc-106)
  (= (road-length city-loc-323 city-loc-106) 11)
  ; 872,501 -> 793,425
  (road city-loc-106 city-loc-323)
  (= (road-length city-loc-106 city-loc-323) 11)
  ; 793,425 -> 745,590
  (road city-loc-323 city-loc-230)
  (= (road-length city-loc-323 city-loc-230) 18)
  ; 745,590 -> 793,425
  (road city-loc-230 city-loc-323)
  (= (road-length city-loc-230 city-loc-323) 18)
  ; 793,425 -> 700,254
  (road city-loc-323 city-loc-267)
  (= (road-length city-loc-323 city-loc-267) 20)
  ; 700,254 -> 793,425
  (road city-loc-267 city-loc-323)
  (= (road-length city-loc-267 city-loc-323) 20)
  ; 793,425 -> 782,325
  (road city-loc-323 city-loc-278)
  (= (road-length city-loc-323 city-loc-278) 11)
  ; 782,325 -> 793,425
  (road city-loc-278 city-loc-323)
  (= (road-length city-loc-278 city-loc-323) 11)
  ; 2380,94 -> 2243,43
  (road city-loc-324 city-loc-268)
  (= (road-length city-loc-324 city-loc-268) 15)
  ; 2243,43 -> 2380,94
  (road city-loc-268 city-loc-324)
  (= (road-length city-loc-268 city-loc-324) 15)
  ; 2380,94 -> 2564,19
  (road city-loc-324 city-loc-316)
  (= (road-length city-loc-324 city-loc-316) 20)
  ; 2564,19 -> 2380,94
  (road city-loc-316 city-loc-324)
  (= (road-length city-loc-316 city-loc-324) 20)
  ; 2380,94 -> 2358,264
  (road city-loc-324 city-loc-322)
  (= (road-length city-loc-324 city-loc-322) 18)
  ; 2358,264 -> 2380,94
  (road city-loc-322 city-loc-324)
  (= (road-length city-loc-322 city-loc-324) 18)
  ; 1902,39 -> 1731,115
  (road city-loc-325 city-loc-133)
  (= (road-length city-loc-325 city-loc-133) 19)
  ; 1731,115 -> 1902,39
  (road city-loc-133 city-loc-325)
  (= (road-length city-loc-133 city-loc-325) 19)
  ; 1902,39 -> 1963,229
  (road city-loc-325 city-loc-219)
  (= (road-length city-loc-325 city-loc-219) 20)
  ; 1963,229 -> 1902,39
  (road city-loc-219 city-loc-325)
  (= (road-length city-loc-219 city-loc-325) 20)
  ; 1753,2777 -> 1868,2846
  (road city-loc-326 city-loc-46)
  (= (road-length city-loc-326 city-loc-46) 14)
  ; 1868,2846 -> 1753,2777
  (road city-loc-46 city-loc-326)
  (= (road-length city-loc-46 city-loc-326) 14)
  ; 1753,2777 -> 1789,2658
  (road city-loc-326 city-loc-101)
  (= (road-length city-loc-326 city-loc-101) 13)
  ; 1789,2658 -> 1753,2777
  (road city-loc-101 city-loc-326)
  (= (road-length city-loc-101 city-loc-326) 13)
  ; 1753,2777 -> 1936,2729
  (road city-loc-326 city-loc-105)
  (= (road-length city-loc-326 city-loc-105) 19)
  ; 1936,2729 -> 1753,2777
  (road city-loc-105 city-loc-326)
  (= (road-length city-loc-105 city-loc-326) 19)
  ; 1753,2777 -> 1640,2673
  (road city-loc-326 city-loc-276)
  (= (road-length city-loc-326 city-loc-276) 16)
  ; 1640,2673 -> 1753,2777
  (road city-loc-276 city-loc-326)
  (= (road-length city-loc-276 city-loc-326) 16)
  ; 1753,2777 -> 1735,2892
  (road city-loc-326 city-loc-296)
  (= (road-length city-loc-326 city-loc-296) 12)
  ; 1735,2892 -> 1753,2777
  (road city-loc-296 city-loc-326)
  (= (road-length city-loc-296 city-loc-326) 12)
  ; 1431,41 -> 1536,197
  (road city-loc-327 city-loc-245)
  (= (road-length city-loc-327 city-loc-245) 19)
  ; 1536,197 -> 1431,41
  (road city-loc-245 city-loc-327)
  (= (road-length city-loc-245 city-loc-327) 19)
  ; 1431,41 -> 1289,70
  (road city-loc-327 city-loc-298)
  (= (road-length city-loc-327 city-loc-298) 15)
  ; 1289,70 -> 1431,41
  (road city-loc-298 city-loc-327)
  (= (road-length city-loc-298 city-loc-327) 15)
  ; 11,3031 -> 113,3053
  (road city-loc-328 city-loc-96)
  (= (road-length city-loc-328 city-loc-96) 11)
  ; 113,3053 -> 11,3031
  (road city-loc-96 city-loc-328)
  (= (road-length city-loc-96 city-loc-328) 11)
  ; 11,3031 -> 118,2836
  (road city-loc-328 city-loc-216)
  (= (road-length city-loc-328 city-loc-216) 23)
  ; 118,2836 -> 11,3031
  (road city-loc-216 city-loc-328)
  (= (road-length city-loc-216 city-loc-328) 23)
  ; 11,3031 -> 12,3218
  (road city-loc-328 city-loc-237)
  (= (road-length city-loc-328 city-loc-237) 19)
  ; 12,3218 -> 11,3031
  (road city-loc-237 city-loc-328)
  (= (road-length city-loc-237 city-loc-328) 19)
  ; 686,2236 -> 506,2115
  (road city-loc-329 city-loc-91)
  (= (road-length city-loc-329 city-loc-91) 22)
  ; 506,2115 -> 686,2236
  (road city-loc-91 city-loc-329)
  (= (road-length city-loc-91 city-loc-329) 22)
  ; 686,2236 -> 643,2339
  (road city-loc-329 city-loc-97)
  (= (road-length city-loc-329 city-loc-97) 12)
  ; 643,2339 -> 686,2236
  (road city-loc-97 city-loc-329)
  (= (road-length city-loc-97 city-loc-329) 12)
  ; 686,2236 -> 493,2297
  (road city-loc-329 city-loc-169)
  (= (road-length city-loc-329 city-loc-169) 21)
  ; 493,2297 -> 686,2236
  (road city-loc-169 city-loc-329)
  (= (road-length city-loc-169 city-loc-329) 21)
  ; 686,2236 -> 734,2077
  (road city-loc-329 city-loc-295)
  (= (road-length city-loc-329 city-loc-295) 17)
  ; 734,2077 -> 686,2236
  (road city-loc-295 city-loc-329)
  (= (road-length city-loc-295 city-loc-329) 17)
  ; 686,2236 -> 896,2177
  (road city-loc-329 city-loc-315)
  (= (road-length city-loc-329 city-loc-315) 22)
  ; 896,2177 -> 686,2236
  (road city-loc-315 city-loc-329)
  (= (road-length city-loc-315 city-loc-329) 22)
  ; 245,435 -> 375,518
  (road city-loc-330 city-loc-84)
  (= (road-length city-loc-330 city-loc-84) 16)
  ; 375,518 -> 245,435
  (road city-loc-84 city-loc-330)
  (= (road-length city-loc-84 city-loc-330) 16)
  ; 245,435 -> 278,314
  (road city-loc-330 city-loc-209)
  (= (road-length city-loc-330 city-loc-209) 13)
  ; 278,314 -> 245,435
  (road city-loc-209 city-loc-330)
  (= (road-length city-loc-209 city-loc-330) 13)
  ; 245,435 -> 153,281
  (road city-loc-330 city-loc-212)
  (= (road-length city-loc-330 city-loc-212) 18)
  ; 153,281 -> 245,435
  (road city-loc-212 city-loc-330)
  (= (road-length city-loc-212 city-loc-330) 18)
  ; 1381,2981 -> 1412,2780
  (road city-loc-331 city-loc-29)
  (= (road-length city-loc-331 city-loc-29) 21)
  ; 1412,2780 -> 1381,2981
  (road city-loc-29 city-loc-331)
  (= (road-length city-loc-29 city-loc-331) 21)
  ; 1381,2981 -> 1165,2972
  (road city-loc-331 city-loc-62)
  (= (road-length city-loc-331 city-loc-62) 22)
  ; 1165,2972 -> 1381,2981
  (road city-loc-62 city-loc-331)
  (= (road-length city-loc-62 city-loc-331) 22)
  ; 1381,2981 -> 1555,3061
  (road city-loc-331 city-loc-115)
  (= (road-length city-loc-331 city-loc-115) 20)
  ; 1555,3061 -> 1381,2981
  (road city-loc-115 city-loc-331)
  (= (road-length city-loc-115 city-loc-331) 20)
  ; 1381,2981 -> 1373,3085
  (road city-loc-331 city-loc-121)
  (= (road-length city-loc-331 city-loc-121) 11)
  ; 1373,3085 -> 1381,2981
  (road city-loc-121 city-loc-331)
  (= (road-length city-loc-121 city-loc-331) 11)
  ; 801,2734 -> 865,2537
  (road city-loc-332 city-loc-85)
  (= (road-length city-loc-332 city-loc-85) 21)
  ; 865,2537 -> 801,2734
  (road city-loc-85 city-loc-332)
  (= (road-length city-loc-85 city-loc-332) 21)
  ; 801,2734 -> 626,2722
  (road city-loc-332 city-loc-159)
  (= (road-length city-loc-332 city-loc-159) 18)
  ; 626,2722 -> 801,2734
  (road city-loc-159 city-loc-332)
  (= (road-length city-loc-159 city-loc-332) 18)
  ; 801,2734 -> 712,2858
  (road city-loc-332 city-loc-218)
  (= (road-length city-loc-332 city-loc-218) 16)
  ; 712,2858 -> 801,2734
  (road city-loc-218 city-loc-332)
  (= (road-length city-loc-218 city-loc-332) 16)
  ; 801,2734 -> 913,2665
  (road city-loc-332 city-loc-252)
  (= (road-length city-loc-332 city-loc-252) 14)
  ; 913,2665 -> 801,2734
  (road city-loc-252 city-loc-332)
  (= (road-length city-loc-252 city-loc-332) 14)
  ; 801,2734 -> 847,2891
  (road city-loc-332 city-loc-287)
  (= (road-length city-loc-332 city-loc-287) 17)
  ; 847,2891 -> 801,2734
  (road city-loc-287 city-loc-332)
  (= (road-length city-loc-287 city-loc-332) 17)
  ; 2490,1173 -> 2526,1309
  (road city-loc-333 city-loc-20)
  (= (road-length city-loc-333 city-loc-20) 15)
  ; 2526,1309 -> 2490,1173
  (road city-loc-20 city-loc-333)
  (= (road-length city-loc-20 city-loc-333) 15)
  ; 2490,1173 -> 2328,1204
  (road city-loc-333 city-loc-31)
  (= (road-length city-loc-333 city-loc-31) 17)
  ; 2328,1204 -> 2490,1173
  (road city-loc-31 city-loc-333)
  (= (road-length city-loc-31 city-loc-333) 17)
  ; 2490,1173 -> 2461,1045
  (road city-loc-333 city-loc-94)
  (= (road-length city-loc-333 city-loc-94) 14)
  ; 2461,1045 -> 2490,1173
  (road city-loc-94 city-loc-333)
  (= (road-length city-loc-94 city-loc-333) 14)
  ; 2490,1173 -> 2618,1107
  (road city-loc-333 city-loc-211)
  (= (road-length city-loc-333 city-loc-211) 15)
  ; 2618,1107 -> 2490,1173
  (road city-loc-211 city-loc-333)
  (= (road-length city-loc-211 city-loc-333) 15)
  ; 2869,1759 -> 2745,1832
  (road city-loc-334 city-loc-102)
  (= (road-length city-loc-334 city-loc-102) 15)
  ; 2745,1832 -> 2869,1759
  (road city-loc-102 city-loc-334)
  (= (road-length city-loc-102 city-loc-334) 15)
  ; 2869,1759 -> 2684,1740
  (road city-loc-334 city-loc-174)
  (= (road-length city-loc-334 city-loc-174) 19)
  ; 2684,1740 -> 2869,1759
  (road city-loc-174 city-loc-334)
  (= (road-length city-loc-174 city-loc-334) 19)
  ; 959,3258 -> 1022,3158
  (road city-loc-335 city-loc-41)
  (= (road-length city-loc-335 city-loc-41) 12)
  ; 1022,3158 -> 959,3258
  (road city-loc-41 city-loc-335)
  (= (road-length city-loc-41 city-loc-335) 12)
  ; 959,3258 -> 756,3329
  (road city-loc-335 city-loc-66)
  (= (road-length city-loc-335 city-loc-66) 22)
  ; 756,3329 -> 959,3258
  (road city-loc-66 city-loc-335)
  (= (road-length city-loc-66 city-loc-335) 22)
  ; 959,3258 -> 1010,3051
  (road city-loc-335 city-loc-126)
  (= (road-length city-loc-335 city-loc-126) 22)
  ; 1010,3051 -> 959,3258
  (road city-loc-126 city-loc-335)
  (= (road-length city-loc-126 city-loc-335) 22)
  ; 959,3258 -> 1068,3277
  (road city-loc-335 city-loc-139)
  (= (road-length city-loc-335 city-loc-139) 12)
  ; 1068,3277 -> 959,3258
  (road city-loc-139 city-loc-335)
  (= (road-length city-loc-139 city-loc-335) 12)
  ; 959,3258 -> 871,3322
  (road city-loc-335 city-loc-266)
  (= (road-length city-loc-335 city-loc-266) 11)
  ; 871,3322 -> 959,3258
  (road city-loc-266 city-loc-335)
  (= (road-length city-loc-266 city-loc-335) 11)
  ; 2010,1214 -> 2117,1045
  (road city-loc-336 city-loc-135)
  (= (road-length city-loc-336 city-loc-135) 20)
  ; 2117,1045 -> 2010,1214
  (road city-loc-135 city-loc-336)
  (= (road-length city-loc-135 city-loc-336) 20)
  ; 2010,1214 -> 2139,1186
  (road city-loc-336 city-loc-170)
  (= (road-length city-loc-336 city-loc-170) 14)
  ; 2139,1186 -> 2010,1214
  (road city-loc-170 city-loc-336)
  (= (road-length city-loc-170 city-loc-336) 14)
  ; 2010,1214 -> 1893,1246
  (road city-loc-336 city-loc-217)
  (= (road-length city-loc-336 city-loc-217) 13)
  ; 1893,1246 -> 2010,1214
  (road city-loc-217 city-loc-336)
  (= (road-length city-loc-217 city-loc-336) 13)
  ; 2010,1214 -> 1883,1093
  (road city-loc-336 city-loc-242)
  (= (road-length city-loc-336 city-loc-242) 18)
  ; 1883,1093 -> 2010,1214
  (road city-loc-242 city-loc-336)
  (= (road-length city-loc-242 city-loc-336) 18)
  ; 1881,2988 -> 1998,3065
  (road city-loc-337 city-loc-25)
  (= (road-length city-loc-337 city-loc-25) 14)
  ; 1998,3065 -> 1881,2988
  (road city-loc-25 city-loc-337)
  (= (road-length city-loc-25 city-loc-337) 14)
  ; 1881,2988 -> 1868,2846
  (road city-loc-337 city-loc-46)
  (= (road-length city-loc-337 city-loc-46) 15)
  ; 1868,2846 -> 1881,2988
  (road city-loc-46 city-loc-337)
  (= (road-length city-loc-46 city-loc-337) 15)
  ; 1881,2988 -> 1735,2892
  (road city-loc-337 city-loc-296)
  (= (road-length city-loc-337 city-loc-296) 18)
  ; 1735,2892 -> 1881,2988
  (road city-loc-296 city-loc-337)
  (= (road-length city-loc-296 city-loc-337) 18)
  ; 808,147 -> 907,305
  (road city-loc-338 city-loc-71)
  (= (road-length city-loc-338 city-loc-71) 19)
  ; 907,305 -> 808,147
  (road city-loc-71 city-loc-338)
  (= (road-length city-loc-71 city-loc-338) 19)
  ; 808,147 -> 747,52
  (road city-loc-338 city-loc-194)
  (= (road-length city-loc-338 city-loc-194) 12)
  ; 747,52 -> 808,147
  (road city-loc-194 city-loc-338)
  (= (road-length city-loc-194 city-loc-338) 12)
  ; 808,147 -> 700,254
  (road city-loc-338 city-loc-267)
  (= (road-length city-loc-338 city-loc-267) 16)
  ; 700,254 -> 808,147
  (road city-loc-267 city-loc-338)
  (= (road-length city-loc-267 city-loc-338) 16)
  ; 808,147 -> 782,325
  (road city-loc-338 city-loc-278)
  (= (road-length city-loc-338 city-loc-278) 18)
  ; 782,325 -> 808,147
  (road city-loc-278 city-loc-338)
  (= (road-length city-loc-278 city-loc-338) 18)
  ; 808,147 -> 924,177
  (road city-loc-338 city-loc-283)
  (= (road-length city-loc-338 city-loc-283) 12)
  ; 924,177 -> 808,147
  (road city-loc-283 city-loc-338)
  (= (road-length city-loc-283 city-loc-338) 12)
  ; 808,147 -> 602,132
  (road city-loc-338 city-loc-297)
  (= (road-length city-loc-338 city-loc-297) 21)
  ; 602,132 -> 808,147
  (road city-loc-297 city-loc-338)
  (= (road-length city-loc-297 city-loc-338) 21)
  ; 2603,1928 -> 2771,2019
  (road city-loc-339 city-loc-44)
  (= (road-length city-loc-339 city-loc-44) 20)
  ; 2771,2019 -> 2603,1928
  (road city-loc-44 city-loc-339)
  (= (road-length city-loc-44 city-loc-339) 20)
  ; 2603,1928 -> 2745,1832
  (road city-loc-339 city-loc-102)
  (= (road-length city-loc-339 city-loc-102) 18)
  ; 2745,1832 -> 2603,1928
  (road city-loc-102 city-loc-339)
  (= (road-length city-loc-102 city-loc-339) 18)
  ; 2603,1928 -> 2496,2060
  (road city-loc-339 city-loc-140)
  (= (road-length city-loc-339 city-loc-140) 17)
  ; 2496,2060 -> 2603,1928
  (road city-loc-140 city-loc-339)
  (= (road-length city-loc-140 city-loc-339) 17)
  ; 2603,1928 -> 2684,1740
  (road city-loc-339 city-loc-174)
  (= (road-length city-loc-339 city-loc-174) 21)
  ; 2684,1740 -> 2603,1928
  (road city-loc-174 city-loc-339)
  (= (road-length city-loc-174 city-loc-339) 21)
  ; 2603,1928 -> 2528,1809
  (road city-loc-339 city-loc-286)
  (= (road-length city-loc-339 city-loc-286) 15)
  ; 2528,1809 -> 2603,1928
  (road city-loc-286 city-loc-339)
  (= (road-length city-loc-286 city-loc-339) 15)
  ; 676,1367 -> 565,1399
  (road city-loc-340 city-loc-70)
  (= (road-length city-loc-340 city-loc-70) 12)
  ; 565,1399 -> 676,1367
  (road city-loc-70 city-loc-340)
  (= (road-length city-loc-70 city-loc-340) 12)
  ; 676,1367 -> 646,1489
  (road city-loc-340 city-loc-113)
  (= (road-length city-loc-340 city-loc-113) 13)
  ; 646,1489 -> 676,1367
  (road city-loc-113 city-loc-340)
  (= (road-length city-loc-113 city-loc-340) 13)
  ; 676,1367 -> 817,1204
  (road city-loc-340 city-loc-166)
  (= (road-length city-loc-340 city-loc-166) 22)
  ; 817,1204 -> 676,1367
  (road city-loc-166 city-loc-340)
  (= (road-length city-loc-166 city-loc-340) 22)
  ; 676,1367 -> 810,1332
  (road city-loc-340 city-loc-193)
  (= (road-length city-loc-340 city-loc-193) 14)
  ; 810,1332 -> 676,1367
  (road city-loc-193 city-loc-340)
  (= (road-length city-loc-193 city-loc-340) 14)
  ; 676,1367 -> 540,1530
  (road city-loc-340 city-loc-274)
  (= (road-length city-loc-340 city-loc-274) 22)
  ; 540,1530 -> 676,1367
  (road city-loc-274 city-loc-340)
  (= (road-length city-loc-274 city-loc-340) 22)
  ; 676,1367 -> 688,1191
  (road city-loc-340 city-loc-319)
  (= (road-length city-loc-340 city-loc-319) 18)
  ; 688,1191 -> 676,1367
  (road city-loc-319 city-loc-340)
  (= (road-length city-loc-319 city-loc-340) 18)
  ; 2198,1779 -> 2233,1612
  (road city-loc-341 city-loc-57)
  (= (road-length city-loc-341 city-loc-57) 18)
  ; 2233,1612 -> 2198,1779
  (road city-loc-57 city-loc-341)
  (= (road-length city-loc-57 city-loc-341) 18)
  ; 2198,1779 -> 2231,1948
  (road city-loc-341 city-loc-154)
  (= (road-length city-loc-341 city-loc-154) 18)
  ; 2231,1948 -> 2198,1779
  (road city-loc-154 city-loc-341)
  (= (road-length city-loc-154 city-loc-341) 18)
  ; 2198,1779 -> 2128,1692
  (road city-loc-341 city-loc-233)
  (= (road-length city-loc-341 city-loc-233) 12)
  ; 2128,1692 -> 2198,1779
  (road city-loc-233 city-loc-341)
  (= (road-length city-loc-233 city-loc-341) 12)
  ; 2198,1779 -> 2315,1717
  (road city-loc-341 city-loc-288)
  (= (road-length city-loc-341 city-loc-288) 14)
  ; 2315,1717 -> 2198,1779
  (road city-loc-288 city-loc-341)
  (= (road-length city-loc-288 city-loc-341) 14)
  ; 2278,1455 -> 2121,1409
  (road city-loc-342 city-loc-8)
  (= (road-length city-loc-342 city-loc-8) 17)
  ; 2121,1409 -> 2278,1455
  (road city-loc-8 city-loc-342)
  (= (road-length city-loc-8 city-loc-342) 17)
  ; 2278,1455 -> 2233,1612
  (road city-loc-342 city-loc-57)
  (= (road-length city-loc-342 city-loc-57) 17)
  ; 2233,1612 -> 2278,1455
  (road city-loc-57 city-loc-342)
  (= (road-length city-loc-57 city-loc-342) 17)
  ; 2278,1455 -> 2384,1610
  (road city-loc-342 city-loc-280)
  (= (road-length city-loc-342 city-loc-280) 19)
  ; 2384,1610 -> 2278,1455
  (road city-loc-280 city-loc-342)
  (= (road-length city-loc-280 city-loc-342) 19)
  ; 1273,3297 -> 1374,3353
  (road city-loc-343 city-loc-103)
  (= (road-length city-loc-343 city-loc-103) 12)
  ; 1374,3353 -> 1273,3297
  (road city-loc-103 city-loc-343)
  (= (road-length city-loc-103 city-loc-343) 12)
  ; 1273,3297 -> 1068,3277
  (road city-loc-343 city-loc-139)
  (= (road-length city-loc-343 city-loc-139) 21)
  ; 1068,3277 -> 1273,3297
  (road city-loc-139 city-loc-343)
  (= (road-length city-loc-139 city-loc-343) 21)
  ; 3077,972 -> 3142,1128
  (road city-loc-344 city-loc-54)
  (= (road-length city-loc-344 city-loc-54) 17)
  ; 3142,1128 -> 3077,972
  (road city-loc-54 city-loc-344)
  (= (road-length city-loc-54 city-loc-344) 17)
  ; 3077,972 -> 2880,975
  (road city-loc-344 city-loc-55)
  (= (road-length city-loc-344 city-loc-55) 20)
  ; 2880,975 -> 3077,972
  (road city-loc-55 city-loc-344)
  (= (road-length city-loc-55 city-loc-344) 20)
  ; 3077,972 -> 3088,801
  (road city-loc-344 city-loc-141)
  (= (road-length city-loc-344 city-loc-141) 18)
  ; 3088,801 -> 3077,972
  (road city-loc-141 city-loc-344)
  (= (road-length city-loc-141 city-loc-344) 18)
  ; 818,1822 -> 984,1745
  (road city-loc-345 city-loc-107)
  (= (road-length city-loc-345 city-loc-107) 19)
  ; 984,1745 -> 818,1822
  (road city-loc-107 city-loc-345)
  (= (road-length city-loc-107 city-loc-345) 19)
  ; 818,1822 -> 643,1932
  (road city-loc-345 city-loc-114)
  (= (road-length city-loc-345 city-loc-114) 21)
  ; 643,1932 -> 818,1822
  (road city-loc-114 city-loc-345)
  (= (road-length city-loc-114 city-loc-345) 21)
  ; 2113,676 -> 2026,851
  (road city-loc-346 city-loc-23)
  (= (road-length city-loc-346 city-loc-23) 20)
  ; 2026,851 -> 2113,676
  (road city-loc-23 city-loc-346)
  (= (road-length city-loc-23 city-loc-346) 20)
  ; 2113,676 -> 2089,527
  (road city-loc-346 city-loc-186)
  (= (road-length city-loc-346 city-loc-186) 16)
  ; 2089,527 -> 2113,676
  (road city-loc-186 city-loc-346)
  (= (road-length city-loc-186 city-loc-346) 16)
  ; 2113,676 -> 2260,597
  (road city-loc-346 city-loc-294)
  (= (road-length city-loc-346 city-loc-294) 17)
  ; 2260,597 -> 2113,676
  (road city-loc-294 city-loc-346)
  (= (road-length city-loc-294 city-loc-346) 17)
  ; 3062,2665 -> 3178,2705
  (road city-loc-347 city-loc-39)
  (= (road-length city-loc-347 city-loc-39) 13)
  ; 3178,2705 -> 3062,2665
  (road city-loc-39 city-loc-347)
  (= (road-length city-loc-39 city-loc-347) 13)
  ; 3062,2665 -> 3168,2829
  (road city-loc-347 city-loc-122)
  (= (road-length city-loc-347 city-loc-122) 20)
  ; 3168,2829 -> 3062,2665
  (road city-loc-122 city-loc-347)
  (= (road-length city-loc-122 city-loc-347) 20)
  ; 3062,2665 -> 2996,2794
  (road city-loc-347 city-loc-164)
  (= (road-length city-loc-347 city-loc-164) 15)
  ; 2996,2794 -> 3062,2665
  (road city-loc-164 city-loc-347)
  (= (road-length city-loc-164 city-loc-347) 15)
  ; 3062,2665 -> 3190,2521
  (road city-loc-347 city-loc-250)
  (= (road-length city-loc-347 city-loc-250) 20)
  ; 3190,2521 -> 3062,2665
  (road city-loc-250 city-loc-347)
  (= (road-length city-loc-250 city-loc-347) 20)
  ; 3062,2665 -> 2893,2687
  (road city-loc-347 city-loc-275)
  (= (road-length city-loc-347 city-loc-275) 17)
  ; 2893,2687 -> 3062,2665
  (road city-loc-275 city-loc-347)
  (= (road-length city-loc-275 city-loc-347) 17)
  ; 2507,1415 -> 2526,1309
  (road city-loc-348 city-loc-20)
  (= (road-length city-loc-348 city-loc-20) 11)
  ; 2526,1309 -> 2507,1415
  (road city-loc-20 city-loc-348)
  (= (road-length city-loc-20 city-loc-348) 11)
  ; 2507,1415 -> 2692,1449
  (road city-loc-348 city-loc-260)
  (= (road-length city-loc-348 city-loc-260) 19)
  ; 2692,1449 -> 2507,1415
  (road city-loc-260 city-loc-348)
  (= (road-length city-loc-260 city-loc-348) 19)
  ; 1053,1539 -> 836,1591
  (road city-loc-349 city-loc-61)
  (= (road-length city-loc-349 city-loc-61) 23)
  ; 836,1591 -> 1053,1539
  (road city-loc-61 city-loc-349)
  (= (road-length city-loc-61 city-loc-349) 23)
  ; 1053,1539 -> 984,1745
  (road city-loc-349 city-loc-107)
  (= (road-length city-loc-349 city-loc-107) 22)
  ; 984,1745 -> 1053,1539
  (road city-loc-107 city-loc-349)
  (= (road-length city-loc-107 city-loc-349) 22)
  ; 1053,1539 -> 1000,1441
  (road city-loc-349 city-loc-120)
  (= (road-length city-loc-349 city-loc-120) 12)
  ; 1000,1441 -> 1053,1539
  (road city-loc-120 city-loc-349)
  (= (road-length city-loc-120 city-loc-349) 12)
  ; 1053,1539 -> 1040,1317
  (road city-loc-349 city-loc-184)
  (= (road-length city-loc-349 city-loc-184) 23)
  ; 1040,1317 -> 1053,1539
  (road city-loc-184 city-loc-349)
  (= (road-length city-loc-184 city-loc-349) 23)
  ; 1053,1539 -> 888,1496
  (road city-loc-349 city-loc-248)
  (= (road-length city-loc-349 city-loc-248) 18)
  ; 888,1496 -> 1053,1539
  (road city-loc-248 city-loc-349)
  (= (road-length city-loc-248 city-loc-349) 18)
  ; 245,2146 -> 201,1973
  (road city-loc-350 city-loc-15)
  (= (road-length city-loc-350 city-loc-15) 18)
  ; 201,1973 -> 245,2146
  (road city-loc-15 city-loc-350)
  (= (road-length city-loc-15 city-loc-350) 18)
  ; 245,2146 -> 215,2364
  (road city-loc-350 city-loc-199)
  (= (road-length city-loc-350 city-loc-199) 22)
  ; 215,2364 -> 245,2146
  (road city-loc-199 city-loc-350)
  (= (road-length city-loc-199 city-loc-350) 22)
  ; 245,2146 -> 84,2210
  (road city-loc-350 city-loc-208)
  (= (road-length city-loc-350 city-loc-208) 18)
  ; 84,2210 -> 245,2146
  (road city-loc-208 city-loc-350)
  (= (road-length city-loc-208 city-loc-350) 18)
  ; 245,2146 -> 158,2075
  (road city-loc-350 city-loc-282)
  (= (road-length city-loc-350 city-loc-282) 12)
  ; 158,2075 -> 245,2146
  (road city-loc-282 city-loc-350)
  (= (road-length city-loc-282 city-loc-350) 12)
  ; 2433,2692 -> 2445,2543
  (road city-loc-351 city-loc-180)
  (= (road-length city-loc-351 city-loc-180) 15)
  ; 2445,2543 -> 2433,2692
  (road city-loc-180 city-loc-351)
  (= (road-length city-loc-180 city-loc-351) 15)
  ; 2433,2692 -> 2544,2651
  (road city-loc-351 city-loc-221)
  (= (road-length city-loc-351 city-loc-221) 12)
  ; 2544,2651 -> 2433,2692
  (road city-loc-221 city-loc-351)
  (= (road-length city-loc-221 city-loc-351) 12)
  ; 532,3275 -> 731,3202
  (road city-loc-352 city-loc-17)
  (= (road-length city-loc-352 city-loc-17) 22)
  ; 731,3202 -> 532,3275
  (road city-loc-17 city-loc-352)
  (= (road-length city-loc-17 city-loc-352) 22)
  ; 532,3275 -> 629,3195
  (road city-loc-352 city-loc-37)
  (= (road-length city-loc-352 city-loc-37) 13)
  ; 629,3195 -> 532,3275
  (road city-loc-37 city-loc-352)
  (= (road-length city-loc-37 city-loc-352) 13)
  ; 532,3275 -> 429,3365
  (road city-loc-352 city-loc-213)
  (= (road-length city-loc-352 city-loc-213) 14)
  ; 429,3365 -> 532,3275
  (road city-loc-213 city-loc-352)
  (= (road-length city-loc-213 city-loc-352) 14)
  ; 1241,478 -> 1259,692
  (road city-loc-353 city-loc-68)
  (= (road-length city-loc-353 city-loc-68) 22)
  ; 1259,692 -> 1241,478
  (road city-loc-68 city-loc-353)
  (= (road-length city-loc-68 city-loc-353) 22)
  ; 1241,478 -> 1193,303
  (road city-loc-353 city-loc-124)
  (= (road-length city-loc-353 city-loc-124) 19)
  ; 1193,303 -> 1241,478
  (road city-loc-124 city-loc-353)
  (= (road-length city-loc-124 city-loc-353) 19)
  ; 1241,478 -> 1363,475
  (road city-loc-353 city-loc-155)
  (= (road-length city-loc-353 city-loc-155) 13)
  ; 1363,475 -> 1241,478
  (road city-loc-155 city-loc-353)
  (= (road-length city-loc-155 city-loc-353) 13)
  ; 1241,478 -> 1309,287
  (road city-loc-353 city-loc-247)
  (= (road-length city-loc-353 city-loc-247) 21)
  ; 1309,287 -> 1241,478
  (road city-loc-247 city-loc-353)
  (= (road-length city-loc-247 city-loc-353) 21)
  ; 1502,501 -> 1363,475
  (road city-loc-354 city-loc-155)
  (= (road-length city-loc-354 city-loc-155) 15)
  ; 1363,475 -> 1502,501
  (road city-loc-155 city-loc-354)
  (= (road-length city-loc-155 city-loc-354) 15)
  ; 1502,501 -> 1635,644
  (road city-loc-354 city-loc-167)
  (= (road-length city-loc-354 city-loc-167) 20)
  ; 1635,644 -> 1502,501
  (road city-loc-167 city-loc-354)
  (= (road-length city-loc-167 city-loc-354) 20)
  ; 1502,501 -> 1443,592
  (road city-loc-354 city-loc-207)
  (= (road-length city-loc-354 city-loc-207) 11)
  ; 1443,592 -> 1502,501
  (road city-loc-207 city-loc-354)
  (= (road-length city-loc-207 city-loc-354) 11)
  ; 1502,501 -> 1505,400
  (road city-loc-354 city-loc-225)
  (= (road-length city-loc-354 city-loc-225) 11)
  ; 1505,400 -> 1502,501
  (road city-loc-225 city-loc-354)
  (= (road-length city-loc-225 city-loc-354) 11)
  ; 1502,501 -> 1671,510
  (road city-loc-354 city-loc-281)
  (= (road-length city-loc-354 city-loc-281) 17)
  ; 1671,510 -> 1502,501
  (road city-loc-281 city-loc-354)
  (= (road-length city-loc-281 city-loc-354) 17)
  ; 2967,1626 -> 2984,1456
  (road city-loc-355 city-loc-149)
  (= (road-length city-loc-355 city-loc-149) 18)
  ; 2984,1456 -> 2967,1626
  (road city-loc-149 city-loc-355)
  (= (road-length city-loc-149 city-loc-355) 18)
  ; 2967,1626 -> 2801,1477
  (road city-loc-355 city-loc-261)
  (= (road-length city-loc-355 city-loc-261) 23)
  ; 2801,1477 -> 2967,1626
  (road city-loc-261 city-loc-355)
  (= (road-length city-loc-261 city-loc-355) 23)
  ; 2967,1626 -> 2869,1759
  (road city-loc-355 city-loc-334)
  (= (road-length city-loc-355 city-loc-334) 17)
  ; 2869,1759 -> 2967,1626
  (road city-loc-334 city-loc-355)
  (= (road-length city-loc-334 city-loc-355) 17)
  ; 1129,725 -> 1259,692
  (road city-loc-356 city-loc-68)
  (= (road-length city-loc-356 city-loc-68) 14)
  ; 1259,692 -> 1129,725
  (road city-loc-68 city-loc-356)
  (= (road-length city-loc-68 city-loc-356) 14)
  ; 1129,725 -> 1052,608
  (road city-loc-356 city-loc-317)
  (= (road-length city-loc-356 city-loc-317) 14)
  ; 1052,608 -> 1129,725
  (road city-loc-317 city-loc-356)
  (= (road-length city-loc-317 city-loc-356) 14)
  ; 2268,1324 -> 2121,1409
  (road city-loc-357 city-loc-8)
  (= (road-length city-loc-357 city-loc-8) 17)
  ; 2121,1409 -> 2268,1324
  (road city-loc-8 city-loc-357)
  (= (road-length city-loc-8 city-loc-357) 17)
  ; 2268,1324 -> 2328,1204
  (road city-loc-357 city-loc-31)
  (= (road-length city-loc-357 city-loc-31) 14)
  ; 2328,1204 -> 2268,1324
  (road city-loc-31 city-loc-357)
  (= (road-length city-loc-31 city-loc-357) 14)
  ; 2268,1324 -> 2139,1186
  (road city-loc-357 city-loc-170)
  (= (road-length city-loc-357 city-loc-170) 19)
  ; 2139,1186 -> 2268,1324
  (road city-loc-170 city-loc-357)
  (= (road-length city-loc-170 city-loc-357) 19)
  ; 2268,1324 -> 2278,1455
  (road city-loc-357 city-loc-342)
  (= (road-length city-loc-357 city-loc-342) 14)
  ; 2278,1455 -> 2268,1324
  (road city-loc-342 city-loc-357)
  (= (road-length city-loc-342 city-loc-357) 14)
  ; 169,3147 -> 113,3053
  (road city-loc-358 city-loc-96)
  (= (road-length city-loc-358 city-loc-96) 11)
  ; 113,3053 -> 169,3147
  (road city-loc-96 city-loc-358)
  (= (road-length city-loc-96 city-loc-358) 11)
  ; 169,3147 -> 312,3114
  (road city-loc-358 city-loc-100)
  (= (road-length city-loc-358 city-loc-100) 15)
  ; 312,3114 -> 169,3147
  (road city-loc-100 city-loc-358)
  (= (road-length city-loc-100 city-loc-358) 15)
  ; 169,3147 -> 12,3218
  (road city-loc-358 city-loc-237)
  (= (road-length city-loc-358 city-loc-237) 18)
  ; 12,3218 -> 169,3147
  (road city-loc-237 city-loc-358)
  (= (road-length city-loc-237 city-loc-358) 18)
  ; 169,3147 -> 44,3315
  (road city-loc-358 city-loc-249)
  (= (road-length city-loc-358 city-loc-249) 21)
  ; 44,3315 -> 169,3147
  (road city-loc-249 city-loc-358)
  (= (road-length city-loc-249 city-loc-358) 21)
  ; 169,3147 -> 11,3031
  (road city-loc-358 city-loc-328)
  (= (road-length city-loc-358 city-loc-328) 20)
  ; 11,3031 -> 169,3147
  (road city-loc-328 city-loc-358)
  (= (road-length city-loc-328 city-loc-358) 20)
  ; 2425,1975 -> 2224,2069
  (road city-loc-359 city-loc-9)
  (= (road-length city-loc-359 city-loc-9) 23)
  ; 2224,2069 -> 2425,1975
  (road city-loc-9 city-loc-359)
  (= (road-length city-loc-9 city-loc-359) 23)
  ; 2425,1975 -> 2496,2060
  (road city-loc-359 city-loc-140)
  (= (road-length city-loc-359 city-loc-140) 12)
  ; 2496,2060 -> 2425,1975
  (road city-loc-140 city-loc-359)
  (= (road-length city-loc-140 city-loc-359) 12)
  ; 2425,1975 -> 2231,1948
  (road city-loc-359 city-loc-154)
  (= (road-length city-loc-359 city-loc-154) 20)
  ; 2231,1948 -> 2425,1975
  (road city-loc-154 city-loc-359)
  (= (road-length city-loc-154 city-loc-359) 20)
  ; 2425,1975 -> 2380,2185
  (road city-loc-359 city-loc-279)
  (= (road-length city-loc-359 city-loc-279) 22)
  ; 2380,2185 -> 2425,1975
  (road city-loc-279 city-loc-359)
  (= (road-length city-loc-279 city-loc-359) 22)
  ; 2425,1975 -> 2528,1809
  (road city-loc-359 city-loc-286)
  (= (road-length city-loc-359 city-loc-286) 20)
  ; 2528,1809 -> 2425,1975
  (road city-loc-286 city-loc-359)
  (= (road-length city-loc-286 city-loc-359) 20)
  ; 2425,1975 -> 2603,1928
  (road city-loc-359 city-loc-339)
  (= (road-length city-loc-359 city-loc-339) 19)
  ; 2603,1928 -> 2425,1975
  (road city-loc-339 city-loc-359)
  (= (road-length city-loc-339 city-loc-359) 19)
  ; 52,465 -> 129,635
  (road city-loc-360 city-loc-18)
  (= (road-length city-loc-360 city-loc-18) 19)
  ; 129,635 -> 52,465
  (road city-loc-18 city-loc-360)
  (= (road-length city-loc-18 city-loc-360) 19)
  ; 52,465 -> 153,281
  (road city-loc-360 city-loc-212)
  (= (road-length city-loc-360 city-loc-212) 21)
  ; 153,281 -> 52,465
  (road city-loc-212 city-loc-360)
  (= (road-length city-loc-212 city-loc-360) 21)
  ; 52,465 -> 245,435
  (road city-loc-360 city-loc-330)
  (= (road-length city-loc-360 city-loc-330) 20)
  ; 245,435 -> 52,465
  (road city-loc-330 city-loc-360)
  (= (road-length city-loc-330 city-loc-360) 20)
  ; 2661,1240 -> 2526,1309
  (road city-loc-361 city-loc-20)
  (= (road-length city-loc-361 city-loc-20) 16)
  ; 2526,1309 -> 2661,1240
  (road city-loc-20 city-loc-361)
  (= (road-length city-loc-20 city-loc-361) 16)
  ; 2661,1240 -> 2618,1107
  (road city-loc-361 city-loc-211)
  (= (road-length city-loc-361 city-loc-211) 14)
  ; 2618,1107 -> 2661,1240
  (road city-loc-211 city-loc-361)
  (= (road-length city-loc-211 city-loc-361) 14)
  ; 2661,1240 -> 2772,1074
  (road city-loc-361 city-loc-222)
  (= (road-length city-loc-361 city-loc-222) 20)
  ; 2772,1074 -> 2661,1240
  (road city-loc-222 city-loc-361)
  (= (road-length city-loc-222 city-loc-361) 20)
  ; 2661,1240 -> 2692,1449
  (road city-loc-361 city-loc-260)
  (= (road-length city-loc-361 city-loc-260) 22)
  ; 2692,1449 -> 2661,1240
  (road city-loc-260 city-loc-361)
  (= (road-length city-loc-260 city-loc-361) 22)
  ; 2661,1240 -> 2778,1314
  (road city-loc-361 city-loc-265)
  (= (road-length city-loc-361 city-loc-265) 14)
  ; 2778,1314 -> 2661,1240
  (road city-loc-265 city-loc-361)
  (= (road-length city-loc-265 city-loc-361) 14)
  ; 2661,1240 -> 2817,1195
  (road city-loc-361 city-loc-305)
  (= (road-length city-loc-361 city-loc-305) 17)
  ; 2817,1195 -> 2661,1240
  (road city-loc-305 city-loc-361)
  (= (road-length city-loc-305 city-loc-361) 17)
  ; 2661,1240 -> 2490,1173
  (road city-loc-361 city-loc-333)
  (= (road-length city-loc-361 city-loc-333) 19)
  ; 2490,1173 -> 2661,1240
  (road city-loc-333 city-loc-361)
  (= (road-length city-loc-333 city-loc-361) 19)
  ; 2121,3094 -> 1998,3065
  (road city-loc-362 city-loc-25)
  (= (road-length city-loc-362 city-loc-25) 13)
  ; 1998,3065 -> 2121,3094
  (road city-loc-25 city-loc-362)
  (= (road-length city-loc-25 city-loc-362) 13)
  ; 2121,3094 -> 2215,2963
  (road city-loc-362 city-loc-88)
  (= (road-length city-loc-362 city-loc-88) 17)
  ; 2215,2963 -> 2121,3094
  (road city-loc-88 city-loc-362)
  (= (road-length city-loc-88 city-loc-362) 17)
  ; 2121,3094 -> 2005,3198
  (road city-loc-362 city-loc-123)
  (= (road-length city-loc-362 city-loc-123) 16)
  ; 2005,3198 -> 2121,3094
  (road city-loc-123 city-loc-362)
  (= (road-length city-loc-123 city-loc-362) 16)
  ; 2121,3094 -> 2313,3088
  (road city-loc-362 city-loc-284)
  (= (road-length city-loc-362 city-loc-284) 20)
  ; 2313,3088 -> 2121,3094
  (road city-loc-284 city-loc-362)
  (= (road-length city-loc-284 city-loc-362) 20)
  ; 2121,3094 -> 2277,3219
  (road city-loc-362 city-loc-300)
  (= (road-length city-loc-362 city-loc-300) 20)
  ; 2277,3219 -> 2121,3094
  (road city-loc-300 city-loc-362)
  (= (road-length city-loc-300 city-loc-362) 20)
  ; 2121,3094 -> 2143,3192
  (road city-loc-362 city-loc-307)
  (= (road-length city-loc-362 city-loc-307) 10)
  ; 2143,3192 -> 2121,3094
  (road city-loc-307 city-loc-362)
  (= (road-length city-loc-307 city-loc-362) 10)
  ; 2352,2071 -> 2224,2069
  (road city-loc-363 city-loc-9)
  (= (road-length city-loc-363 city-loc-9) 13)
  ; 2224,2069 -> 2352,2071
  (road city-loc-9 city-loc-363)
  (= (road-length city-loc-9 city-loc-363) 13)
  ; 2352,2071 -> 2496,2060
  (road city-loc-363 city-loc-140)
  (= (road-length city-loc-363 city-loc-140) 15)
  ; 2496,2060 -> 2352,2071
  (road city-loc-140 city-loc-363)
  (= (road-length city-loc-140 city-loc-363) 15)
  ; 2352,2071 -> 2231,1948
  (road city-loc-363 city-loc-154)
  (= (road-length city-loc-363 city-loc-154) 18)
  ; 2231,1948 -> 2352,2071
  (road city-loc-154 city-loc-363)
  (= (road-length city-loc-154 city-loc-363) 18)
  ; 2352,2071 -> 2380,2185
  (road city-loc-363 city-loc-279)
  (= (road-length city-loc-363 city-loc-279) 12)
  ; 2380,2185 -> 2352,2071
  (road city-loc-279 city-loc-363)
  (= (road-length city-loc-279 city-loc-363) 12)
  ; 2352,2071 -> 2303,2255
  (road city-loc-363 city-loc-309)
  (= (road-length city-loc-363 city-loc-309) 19)
  ; 2303,2255 -> 2352,2071
  (road city-loc-309 city-loc-363)
  (= (road-length city-loc-309 city-loc-363) 19)
  ; 2352,2071 -> 2425,1975
  (road city-loc-363 city-loc-359)
  (= (road-length city-loc-363 city-loc-359) 13)
  ; 2425,1975 -> 2352,2071
  (road city-loc-359 city-loc-363)
  (= (road-length city-loc-359 city-loc-363) 13)
  ; 3095,1675 -> 3183,1855
  (road city-loc-364 city-loc-74)
  (= (road-length city-loc-364 city-loc-74) 20)
  ; 3183,1855 -> 3095,1675
  (road city-loc-74 city-loc-364)
  (= (road-length city-loc-74 city-loc-364) 20)
  ; 3095,1675 -> 2967,1626
  (road city-loc-364 city-loc-355)
  (= (road-length city-loc-364 city-loc-355) 14)
  ; 2967,1626 -> 3095,1675
  (road city-loc-355 city-loc-364)
  (= (road-length city-loc-355 city-loc-364) 14)
  ; 2314,2940 -> 2215,2963
  (road city-loc-365 city-loc-88)
  (= (road-length city-loc-365 city-loc-88) 11)
  ; 2215,2963 -> 2314,2940
  (road city-loc-88 city-loc-365)
  (= (road-length city-loc-88 city-loc-365) 11)
  ; 2314,2940 -> 2428,2938
  (road city-loc-365 city-loc-146)
  (= (road-length city-loc-365 city-loc-146) 12)
  ; 2428,2938 -> 2314,2940
  (road city-loc-146 city-loc-365)
  (= (road-length city-loc-146 city-loc-365) 12)
  ; 2314,2940 -> 2313,3088
  (road city-loc-365 city-loc-284)
  (= (road-length city-loc-365 city-loc-284) 15)
  ; 2313,3088 -> 2314,2940
  (road city-loc-284 city-loc-365)
  (= (road-length city-loc-284 city-loc-365) 15)
  ; 1551,2042 -> 1656,2185
  (road city-loc-366 city-loc-109)
  (= (road-length city-loc-366 city-loc-109) 18)
  ; 1656,2185 -> 1551,2042
  (road city-loc-109 city-loc-366)
  (= (road-length city-loc-109 city-loc-366) 18)
  ; 1551,2042 -> 1552,1930
  (road city-loc-366 city-loc-144)
  (= (road-length city-loc-366 city-loc-144) 12)
  ; 1552,1930 -> 1551,2042
  (road city-loc-144 city-loc-366)
  (= (road-length city-loc-144 city-loc-366) 12)
  ; 1551,2042 -> 1652,1938
  (road city-loc-366 city-loc-243)
  (= (road-length city-loc-366 city-loc-243) 15)
  ; 1652,1938 -> 1551,2042
  (road city-loc-243 city-loc-366)
  (= (road-length city-loc-243 city-loc-366) 15)
  ; 1551,2042 -> 1428,2128
  (road city-loc-366 city-loc-263)
  (= (road-length city-loc-366 city-loc-263) 15)
  ; 1428,2128 -> 1551,2042
  (road city-loc-263 city-loc-366)
  (= (road-length city-loc-263 city-loc-366) 15)
  ; 1989,1054 -> 2026,851
  (road city-loc-367 city-loc-23)
  (= (road-length city-loc-367 city-loc-23) 21)
  ; 2026,851 -> 1989,1054
  (road city-loc-23 city-loc-367)
  (= (road-length city-loc-23 city-loc-367) 21)
  ; 1989,1054 -> 2117,1045
  (road city-loc-367 city-loc-135)
  (= (road-length city-loc-367 city-loc-135) 13)
  ; 2117,1045 -> 1989,1054
  (road city-loc-135 city-loc-367)
  (= (road-length city-loc-135 city-loc-367) 13)
  ; 1989,1054 -> 2139,1186
  (road city-loc-367 city-loc-170)
  (= (road-length city-loc-367 city-loc-170) 20)
  ; 2139,1186 -> 1989,1054
  (road city-loc-170 city-loc-367)
  (= (road-length city-loc-170 city-loc-367) 20)
  ; 1989,1054 -> 1839,893
  (road city-loc-367 city-loc-173)
  (= (road-length city-loc-367 city-loc-173) 22)
  ; 1839,893 -> 1989,1054
  (road city-loc-173 city-loc-367)
  (= (road-length city-loc-173 city-loc-367) 22)
  ; 1989,1054 -> 1893,1246
  (road city-loc-367 city-loc-217)
  (= (road-length city-loc-367 city-loc-217) 22)
  ; 1893,1246 -> 1989,1054
  (road city-loc-217 city-loc-367)
  (= (road-length city-loc-217 city-loc-367) 22)
  ; 1989,1054 -> 1883,1093
  (road city-loc-367 city-loc-242)
  (= (road-length city-loc-367 city-loc-242) 12)
  ; 1883,1093 -> 1989,1054
  (road city-loc-242 city-loc-367)
  (= (road-length city-loc-242 city-loc-367) 12)
  ; 1989,1054 -> 2010,1214
  (road city-loc-367 city-loc-336)
  (= (road-length city-loc-367 city-loc-336) 17)
  ; 2010,1214 -> 1989,1054
  (road city-loc-336 city-loc-367)
  (= (road-length city-loc-336 city-loc-367) 17)
  ; 1030,772 -> 927,620
  (road city-loc-368 city-loc-244)
  (= (road-length city-loc-368 city-loc-244) 19)
  ; 927,620 -> 1030,772
  (road city-loc-244 city-loc-368)
  (= (road-length city-loc-244 city-loc-368) 19)
  ; 1030,772 -> 884,932
  (road city-loc-368 city-loc-273)
  (= (road-length city-loc-368 city-loc-273) 22)
  ; 884,932 -> 1030,772
  (road city-loc-273 city-loc-368)
  (= (road-length city-loc-273 city-loc-368) 22)
  ; 1030,772 -> 856,832
  (road city-loc-368 city-loc-293)
  (= (road-length city-loc-368 city-loc-293) 19)
  ; 856,832 -> 1030,772
  (road city-loc-293 city-loc-368)
  (= (road-length city-loc-293 city-loc-368) 19)
  ; 1030,772 -> 1052,608
  (road city-loc-368 city-loc-317)
  (= (road-length city-loc-368 city-loc-317) 17)
  ; 1052,608 -> 1030,772
  (road city-loc-317 city-loc-368)
  (= (road-length city-loc-317 city-loc-368) 17)
  ; 1030,772 -> 1129,725
  (road city-loc-368 city-loc-356)
  (= (road-length city-loc-368 city-loc-356) 11)
  ; 1129,725 -> 1030,772
  (road city-loc-356 city-loc-368)
  (= (road-length city-loc-356 city-loc-368) 11)
  ; 473,1916 -> 366,1870
  (road city-loc-369 city-loc-26)
  (= (road-length city-loc-369 city-loc-26) 12)
  ; 366,1870 -> 473,1916
  (road city-loc-26 city-loc-369)
  (= (road-length city-loc-26 city-loc-369) 12)
  ; 473,1916 -> 506,2115
  (road city-loc-369 city-loc-91)
  (= (road-length city-loc-369 city-loc-91) 21)
  ; 506,2115 -> 473,1916
  (road city-loc-91 city-loc-369)
  (= (road-length city-loc-91 city-loc-369) 21)
  ; 473,1916 -> 643,1932
  (road city-loc-369 city-loc-114)
  (= (road-length city-loc-369 city-loc-114) 18)
  ; 643,1932 -> 473,1916
  (road city-loc-114 city-loc-369)
  (= (road-length city-loc-114 city-loc-369) 18)
  ; 473,1916 -> 557,1789
  (road city-loc-369 city-loc-310)
  (= (road-length city-loc-369 city-loc-310) 16)
  ; 557,1789 -> 473,1916
  (road city-loc-310 city-loc-369)
  (= (road-length city-loc-310 city-loc-369) 16)
  ; 3039,2433 -> 3106,2356
  (road city-loc-370 city-loc-87)
  (= (road-length city-loc-370 city-loc-87) 11)
  ; 3106,2356 -> 3039,2433
  (road city-loc-87 city-loc-370)
  (= (road-length city-loc-87 city-loc-370) 11)
  ; 3039,2433 -> 2931,2466
  (road city-loc-370 city-loc-158)
  (= (road-length city-loc-370 city-loc-158) 12)
  ; 2931,2466 -> 3039,2433
  (road city-loc-158 city-loc-370)
  (= (road-length city-loc-158 city-loc-370) 12)
  ; 3039,2433 -> 3190,2521
  (road city-loc-370 city-loc-250)
  (= (road-length city-loc-370 city-loc-250) 18)
  ; 3190,2521 -> 3039,2433
  (road city-loc-250 city-loc-370)
  (= (road-length city-loc-250 city-loc-370) 18)
  ; 3039,2433 -> 3040,2247
  (road city-loc-370 city-loc-256)
  (= (road-length city-loc-370 city-loc-256) 19)
  ; 3040,2247 -> 3039,2433
  (road city-loc-256 city-loc-370)
  (= (road-length city-loc-256 city-loc-370) 19)
  ; 1002,2034 -> 1107,2111
  (road city-loc-371 city-loc-2)
  (= (road-length city-loc-371 city-loc-2) 13)
  ; 1107,2111 -> 1002,2034
  (road city-loc-2 city-loc-371)
  (= (road-length city-loc-2 city-loc-371) 13)
  ; 1002,2034 -> 1214,2084
  (road city-loc-371 city-loc-178)
  (= (road-length city-loc-371 city-loc-178) 22)
  ; 1214,2084 -> 1002,2034
  (road city-loc-178 city-loc-371)
  (= (road-length city-loc-178 city-loc-371) 22)
  ; 1002,2034 -> 896,2177
  (road city-loc-371 city-loc-315)
  (= (road-length city-loc-371 city-loc-315) 18)
  ; 896,2177 -> 1002,2034
  (road city-loc-315 city-loc-371)
  (= (road-length city-loc-315 city-loc-371) 18)
  ; 404,722 -> 375,518
  (road city-loc-372 city-loc-84)
  (= (road-length city-loc-372 city-loc-84) 21)
  ; 375,518 -> 404,722
  (road city-loc-84 city-loc-372)
  (= (road-length city-loc-84 city-loc-372) 21)
  ; 404,722 -> 241,734
  (road city-loc-372 city-loc-125)
  (= (road-length city-loc-372 city-loc-125) 17)
  ; 241,734 -> 404,722
  (road city-loc-125 city-loc-372)
  (= (road-length city-loc-125 city-loc-372) 17)
  ; 404,722 -> 315,832
  (road city-loc-372 city-loc-137)
  (= (road-length city-loc-372 city-loc-137) 15)
  ; 315,832 -> 404,722
  (road city-loc-137 city-loc-372)
  (= (road-length city-loc-137 city-loc-372) 15)
  ; 404,722 -> 477,890
  (road city-loc-372 city-loc-312)
  (= (road-length city-loc-372 city-loc-312) 19)
  ; 477,890 -> 404,722
  (road city-loc-312 city-loc-372)
  (= (road-length city-loc-312 city-loc-372) 19)
  ; 404,722 -> 527,739
  (road city-loc-372 city-loc-318)
  (= (road-length city-loc-372 city-loc-318) 13)
  ; 527,739 -> 404,722
  (road city-loc-318 city-loc-372)
  (= (road-length city-loc-318 city-loc-372) 13)
  ; 1179,3264 -> 1022,3158
  (road city-loc-373 city-loc-41)
  (= (road-length city-loc-373 city-loc-41) 19)
  ; 1022,3158 -> 1179,3264
  (road city-loc-41 city-loc-373)
  (= (road-length city-loc-41 city-loc-373) 19)
  ; 1179,3264 -> 1374,3353
  (road city-loc-373 city-loc-103)
  (= (road-length city-loc-373 city-loc-103) 22)
  ; 1374,3353 -> 1179,3264
  (road city-loc-103 city-loc-373)
  (= (road-length city-loc-103 city-loc-373) 22)
  ; 1179,3264 -> 1153,3077
  (road city-loc-373 city-loc-132)
  (= (road-length city-loc-373 city-loc-132) 19)
  ; 1153,3077 -> 1179,3264
  (road city-loc-132 city-loc-373)
  (= (road-length city-loc-132 city-loc-373) 19)
  ; 1179,3264 -> 1068,3277
  (road city-loc-373 city-loc-139)
  (= (road-length city-loc-373 city-loc-139) 12)
  ; 1068,3277 -> 1179,3264
  (road city-loc-139 city-loc-373)
  (= (road-length city-loc-139 city-loc-373) 12)
  ; 1179,3264 -> 959,3258
  (road city-loc-373 city-loc-335)
  (= (road-length city-loc-373 city-loc-335) 22)
  ; 959,3258 -> 1179,3264
  (road city-loc-335 city-loc-373)
  (= (road-length city-loc-335 city-loc-373) 22)
  ; 1179,3264 -> 1273,3297
  (road city-loc-373 city-loc-343)
  (= (road-length city-loc-373 city-loc-343) 10)
  ; 1273,3297 -> 1179,3264
  (road city-loc-343 city-loc-373)
  (= (road-length city-loc-343 city-loc-373) 10)
  ; 2987,1316 -> 2886,1397
  (road city-loc-374 city-loc-24)
  (= (road-length city-loc-374 city-loc-24) 13)
  ; 2886,1397 -> 2987,1316
  (road city-loc-24 city-loc-374)
  (= (road-length city-loc-24 city-loc-374) 13)
  ; 2987,1316 -> 2948,1159
  (road city-loc-374 city-loc-98)
  (= (road-length city-loc-374 city-loc-98) 17)
  ; 2948,1159 -> 2987,1316
  (road city-loc-98 city-loc-374)
  (= (road-length city-loc-98 city-loc-374) 17)
  ; 2987,1316 -> 3138,1349
  (road city-loc-374 city-loc-147)
  (= (road-length city-loc-374 city-loc-147) 16)
  ; 3138,1349 -> 2987,1316
  (road city-loc-147 city-loc-374)
  (= (road-length city-loc-147 city-loc-374) 16)
  ; 2987,1316 -> 2984,1456
  (road city-loc-374 city-loc-149)
  (= (road-length city-loc-374 city-loc-149) 14)
  ; 2984,1456 -> 2987,1316
  (road city-loc-149 city-loc-374)
  (= (road-length city-loc-149 city-loc-374) 14)
  ; 2987,1316 -> 2778,1314
  (road city-loc-374 city-loc-265)
  (= (road-length city-loc-374 city-loc-265) 21)
  ; 2778,1314 -> 2987,1316
  (road city-loc-265 city-loc-374)
  (= (road-length city-loc-265 city-loc-374) 21)
  ; 2987,1316 -> 2817,1195
  (road city-loc-374 city-loc-305)
  (= (road-length city-loc-374 city-loc-305) 21)
  ; 2817,1195 -> 2987,1316
  (road city-loc-305 city-loc-374)
  (= (road-length city-loc-305 city-loc-374) 21)
  ; 793,1967 -> 643,1932
  (road city-loc-375 city-loc-114)
  (= (road-length city-loc-375 city-loc-114) 16)
  ; 643,1932 -> 793,1967
  (road city-loc-114 city-loc-375)
  (= (road-length city-loc-114 city-loc-375) 16)
  ; 793,1967 -> 734,2077
  (road city-loc-375 city-loc-295)
  (= (road-length city-loc-375 city-loc-295) 13)
  ; 734,2077 -> 793,1967
  (road city-loc-295 city-loc-375)
  (= (road-length city-loc-295 city-loc-375) 13)
  ; 793,1967 -> 818,1822
  (road city-loc-375 city-loc-345)
  (= (road-length city-loc-375 city-loc-345) 15)
  ; 818,1822 -> 793,1967
  (road city-loc-345 city-loc-375)
  (= (road-length city-loc-345 city-loc-375) 15)
  ; 793,1967 -> 1002,2034
  (road city-loc-375 city-loc-371)
  (= (road-length city-loc-375 city-loc-371) 22)
  ; 1002,2034 -> 793,1967
  (road city-loc-371 city-loc-375)
  (= (road-length city-loc-371 city-loc-375) 22)
  (at package-1 city-loc-271)
  (at package-2 city-loc-288)
  (at package-3 city-loc-23)
  (at package-4 city-loc-190)
  (at package-5 city-loc-67)
  (at package-6 city-loc-340)
  (at package-7 city-loc-188)
  (at package-8 city-loc-178)
  (at package-9 city-loc-173)
  (at package-10 city-loc-55)
  (at package-11 city-loc-37)
  (at package-12 city-loc-53)
  (at package-13 city-loc-275)
  (at package-14 city-loc-344)
  (at package-15 city-loc-191)
  (at package-16 city-loc-1)
  (at package-17 city-loc-356)
  (at package-18 city-loc-64)
  (at package-19 city-loc-283)
  (at package-20 city-loc-271)
  (at package-21 city-loc-332)
  (at package-22 city-loc-60)
  (at package-23 city-loc-373)
  (at package-24 city-loc-352)
  (at package-25 city-loc-170)
  (at package-26 city-loc-23)
  (at package-27 city-loc-319)
  (at package-28 city-loc-285)
  (at package-29 city-loc-253)
  (at package-30 city-loc-39)
  (at package-31 city-loc-106)
  (at package-32 city-loc-145)
  (at package-33 city-loc-76)
  (at package-34 city-loc-298)
  (at package-35 city-loc-107)
  (at package-36 city-loc-38)
  (at package-37 city-loc-251)
  (at package-38 city-loc-285)
  (at package-39 city-loc-283)
  (at package-40 city-loc-9)
  (at package-41 city-loc-343)
  (at package-42 city-loc-91)
  (at package-43 city-loc-251)
  (at package-44 city-loc-190)
  (at package-45 city-loc-345)
  (at package-46 city-loc-265)
  (at package-47 city-loc-259)
  (at package-48 city-loc-276)
  (at package-49 city-loc-141)
  (at package-50 city-loc-127)
  (at package-51 city-loc-246)
  (at package-52 city-loc-21)
  (at package-53 city-loc-355)
  (at package-54 city-loc-22)
  (at package-55 city-loc-279)
  (at package-56 city-loc-83)
  (at package-57 city-loc-172)
  (at package-58 city-loc-281)
  (at package-59 city-loc-182)
  (at package-60 city-loc-71)
  (at package-61 city-loc-274)
  (at package-62 city-loc-122)
  (at package-63 city-loc-136)
  (at package-64 city-loc-22)
  (at package-65 city-loc-89)
  (at package-66 city-loc-282)
  (at package-67 city-loc-183)
  (at package-68 city-loc-55)
  (at package-69 city-loc-113)
  (at package-70 city-loc-173)
  (at package-71 city-loc-131)
  (at package-72 city-loc-83)
  (at package-73 city-loc-230)
  (at package-74 city-loc-293)
  (at package-75 city-loc-154)
  (at package-76 city-loc-268)
  (at package-77 city-loc-204)
  (at package-78 city-loc-21)
  (at package-79 city-loc-244)
  (at package-80 city-loc-23)
  (at package-81 city-loc-202)
  (at package-82 city-loc-52)
  (at package-83 city-loc-118)
  (at package-84 city-loc-343)
  (at package-85 city-loc-39)
  (at package-86 city-loc-207)
  (at package-87 city-loc-44)
  (at package-88 city-loc-302)
  (at package-89 city-loc-102)
  (at package-90 city-loc-291)
  (at package-91 city-loc-134)
  (at package-92 city-loc-101)
  (at package-93 city-loc-319)
  (at package-94 city-loc-27)
  (at package-95 city-loc-88)
  (at package-96 city-loc-100)
  (at package-97 city-loc-238)
  (at package-98 city-loc-110)
  (at package-99 city-loc-304)
  (at package-100 city-loc-119)
  (at package-101 city-loc-2)
  (at package-102 city-loc-88)
  (at package-103 city-loc-156)
  (at package-104 city-loc-265)
  (at package-105 city-loc-21)
  (at package-106 city-loc-268)
  (at package-107 city-loc-133)
  (at package-108 city-loc-119)
  (at package-109 city-loc-182)
  (at package-110 city-loc-287)
  (at package-111 city-loc-2)
  (at package-112 city-loc-65)
  (at package-113 city-loc-113)
  (at package-114 city-loc-190)
  (at package-115 city-loc-110)
  (at package-116 city-loc-345)
  (at package-117 city-loc-71)
  (at package-118 city-loc-294)
  (at package-119 city-loc-196)
  (at package-120 city-loc-154)
  (at package-121 city-loc-267)
  (at package-122 city-loc-299)
  (at package-123 city-loc-374)
  (at package-124 city-loc-71)
  (at package-125 city-loc-239)
  (at package-126 city-loc-251)
  (at package-127 city-loc-225)
  (at package-128 city-loc-88)
  (at package-129 city-loc-191)
  (at package-130 city-loc-134)
  (at package-131 city-loc-48)
  (at package-132 city-loc-70)
  (at package-133 city-loc-242)
  (at package-134 city-loc-296)
  (at package-135 city-loc-271)
  (at package-136 city-loc-270)
  (at package-137 city-loc-107)
  (at package-138 city-loc-338)
  (at package-139 city-loc-234)
  (at package-140 city-loc-128)
  (at package-141 city-loc-49)
  (at package-142 city-loc-152)
  (at package-143 city-loc-101)
  (at package-144 city-loc-59)
  (at package-145 city-loc-110)
  (at package-146 city-loc-369)
  (at package-147 city-loc-234)
  (at package-148 city-loc-157)
  (at package-149 city-loc-127)
  (at package-150 city-loc-132)
  (at package-151 city-loc-370)
  (at package-152 city-loc-334)
  (at package-153 city-loc-141)
  (at package-154 city-loc-356)
  (at package-155 city-loc-273)
  (at package-156 city-loc-116)
  (at package-157 city-loc-104)
  (at package-158 city-loc-122)
  (at package-159 city-loc-208)
  (at package-160 city-loc-222)
  (at package-161 city-loc-184)
  (at package-162 city-loc-7)
  (at package-163 city-loc-106)
  (at package-164 city-loc-31)
  (at package-165 city-loc-227)
  (at package-166 city-loc-192)
  (at package-167 city-loc-60)
  (at package-168 city-loc-321)
  (at package-169 city-loc-314)
  (at package-170 city-loc-102)
  (at package-171 city-loc-10)
  (at package-172 city-loc-311)
  (at package-173 city-loc-260)
  (at package-174 city-loc-36)
  (at package-175 city-loc-21)
  (at package-176 city-loc-350)
  (at package-177 city-loc-13)
  (at package-178 city-loc-107)
  (at package-179 city-loc-317)
  (at package-180 city-loc-235)
  (at package-181 city-loc-69)
  (at package-182 city-loc-193)
  (at package-183 city-loc-23)
  (at package-184 city-loc-38)
  (at package-185 city-loc-65)
  (at package-186 city-loc-223)
  (at package-187 city-loc-358)
  (at package-188 city-loc-238)
  (at package-189 city-loc-130)
  (at package-190 city-loc-205)
  (at package-191 city-loc-272)
  (at package-192 city-loc-183)
  (at package-193 city-loc-72)
  (at package-194 city-loc-110)
  (at package-195 city-loc-104)
  (at package-196 city-loc-90)
  (at package-197 city-loc-38)
  (at package-198 city-loc-310)
  (at package-199 city-loc-150)
  (at package-200 city-loc-301)
  (at package-201 city-loc-347)
  (at package-202 city-loc-163)
  (at package-203 city-loc-60)
  (at package-204 city-loc-347)
  (at package-205 city-loc-223)
  (at package-206 city-loc-104)
  (at package-207 city-loc-12)
  (at package-208 city-loc-234)
  (at package-209 city-loc-280)
  (at package-210 city-loc-76)
  (at package-211 city-loc-208)
  (at package-212 city-loc-16)
  (at package-213 city-loc-281)
  (at package-214 city-loc-17)
  (at package-215 city-loc-27)
  (at package-216 city-loc-349)
  (at package-217 city-loc-61)
  (at package-218 city-loc-108)
  (at package-219 city-loc-128)
  (at package-220 city-loc-214)
  (at package-221 city-loc-352)
  (at package-222 city-loc-110)
  (at package-223 city-loc-152)
  (at package-224 city-loc-287)
  (at package-225 city-loc-271)
  (at package-226 city-loc-219)
  (at package-227 city-loc-185)
  (at package-228 city-loc-230)
  (at package-229 city-loc-31)
  (at package-230 city-loc-44)
  (at package-231 city-loc-319)
  (at package-232 city-loc-104)
  (at package-233 city-loc-210)
  (at package-234 city-loc-256)
  (at package-235 city-loc-171)
  (at package-236 city-loc-343)
  (at package-237 city-loc-226)
  (at package-238 city-loc-128)
  (at package-239 city-loc-56)
  (at package-240 city-loc-292)
  (at package-241 city-loc-140)
  (at package-242 city-loc-268)
  (at package-243 city-loc-62)
  (at package-244 city-loc-285)
  (at package-245 city-loc-37)
  (at package-246 city-loc-183)
  (at package-247 city-loc-292)
  (at package-248 city-loc-73)
  (at package-249 city-loc-95)
  (at package-250 city-loc-76)
  (at package-251 city-loc-92)
  (at package-252 city-loc-205)
  (at package-253 city-loc-29)
  (at package-254 city-loc-156)
  (at package-255 city-loc-183)
  (at package-256 city-loc-293)
  (at package-257 city-loc-253)
  (at package-258 city-loc-366)
  (at package-259 city-loc-275)
  (at package-260 city-loc-317)
  (at package-261 city-loc-14)
  (at package-262 city-loc-15)
  (at package-263 city-loc-247)
  (at package-264 city-loc-126)
  (at package-265 city-loc-176)
  (at package-266 city-loc-359)
  (at package-267 city-loc-123)
  (at package-268 city-loc-190)
  (at package-269 city-loc-57)
  (at package-270 city-loc-46)
  (at package-271 city-loc-316)
  (at package-272 city-loc-132)
  (at package-273 city-loc-177)
  (at package-274 city-loc-348)
  (at package-275 city-loc-230)
  (at package-276 city-loc-8)
  (at package-277 city-loc-254)
  (at package-278 city-loc-190)
  (at package-279 city-loc-150)
  (at package-280 city-loc-312)
  (at package-281 city-loc-286)
  (at package-282 city-loc-185)
  (at package-283 city-loc-222)
  (at package-284 city-loc-175)
  (at package-285 city-loc-249)
  (at package-286 city-loc-312)
  (at package-287 city-loc-307)
  (at package-288 city-loc-352)
  (at package-289 city-loc-84)
  (at package-290 city-loc-104)
  (at package-291 city-loc-317)
  (at package-292 city-loc-188)
  (at package-293 city-loc-97)
  (at package-294 city-loc-161)
  (at package-295 city-loc-97)
  (at package-296 city-loc-116)
  (at package-297 city-loc-95)
  (at package-298 city-loc-167)
  (at package-299 city-loc-312)
  (at package-300 city-loc-272)
  (at package-301 city-loc-220)
  (at package-302 city-loc-100)
  (at package-303 city-loc-242)
  (at package-304 city-loc-277)
  (at package-305 city-loc-70)
  (at package-306 city-loc-60)
  (at package-307 city-loc-172)
  (at package-308 city-loc-253)
  (at package-309 city-loc-78)
  (at package-310 city-loc-327)
  (at package-311 city-loc-303)
  (at package-312 city-loc-227)
  (at package-313 city-loc-173)
  (at package-314 city-loc-258)
  (at package-315 city-loc-321)
  (at package-316 city-loc-9)
  (at package-317 city-loc-343)
  (at package-318 city-loc-222)
  (at package-319 city-loc-42)
  (at package-320 city-loc-180)
  (at package-321 city-loc-229)
  (at package-322 city-loc-45)
  (at package-323 city-loc-312)
  (at package-324 city-loc-320)
  (at package-325 city-loc-57)
  (at package-326 city-loc-355)
  (at package-327 city-loc-87)
  (at package-328 city-loc-110)
  (at package-329 city-loc-19)
  (at package-330 city-loc-267)
  (at package-331 city-loc-328)
  (at package-332 city-loc-192)
  (at package-333 city-loc-344)
  (at package-334 city-loc-177)
  (at package-335 city-loc-211)
  (at package-336 city-loc-322)
  (at package-337 city-loc-93)
  (at package-338 city-loc-284)
  (at package-339 city-loc-102)
  (at package-340 city-loc-312)
  (at package-341 city-loc-269)
  (at package-342 city-loc-360)
  (at package-343 city-loc-338)
  (at package-344 city-loc-58)
  (at package-345 city-loc-149)
  (at package-346 city-loc-165)
  (at package-347 city-loc-342)
  (at package-348 city-loc-51)
  (at package-349 city-loc-168)
  (at package-350 city-loc-246)
  (at package-351 city-loc-89)
  (at package-352 city-loc-61)
  (at package-353 city-loc-222)
  (at package-354 city-loc-178)
  (at package-355 city-loc-23)
  (at package-356 city-loc-290)
  (at package-357 city-loc-347)
  (at package-358 city-loc-163)
  (at package-359 city-loc-295)
  (at package-360 city-loc-253)
  (at package-361 city-loc-100)
  (at package-362 city-loc-272)
  (at package-363 city-loc-26)
  (at package-364 city-loc-311)
  (at package-365 city-loc-253)
  (at package-366 city-loc-208)
  (at package-367 city-loc-14)
  (at package-368 city-loc-106)
  (at package-369 city-loc-353)
  (at package-370 city-loc-260)
  (at package-371 city-loc-18)
  (at package-372 city-loc-128)
  (at package-373 city-loc-193)
  (at package-374 city-loc-201)
  (at package-375 city-loc-328)
  (at truck-1 city-loc-22)
  (capacity truck-1 capacity-2)
  (at truck-2 city-loc-235)
  (capacity truck-2 capacity-3)
  (at truck-3 city-loc-250)
  (capacity truck-3 capacity-4)
  (at truck-4 city-loc-61)
  (capacity truck-4 capacity-3)
  (at truck-5 city-loc-150)
  (capacity truck-5 capacity-4)
  (at truck-6 city-loc-163)
  (capacity truck-6 capacity-2)
  (at truck-7 city-loc-56)
  (capacity truck-7 capacity-2)
  (at truck-8 city-loc-362)
  (capacity truck-8 capacity-2)
  (at truck-9 city-loc-299)
  (capacity truck-9 capacity-2)
  (at truck-10 city-loc-316)
  (capacity truck-10 capacity-2)
  (at truck-11 city-loc-28)
  (capacity truck-11 capacity-4)
  (at truck-12 city-loc-188)
  (capacity truck-12 capacity-2)
  (at truck-13 city-loc-111)
  (capacity truck-13 capacity-2)
  (at truck-14 city-loc-256)
  (capacity truck-14 capacity-4)
  (at truck-15 city-loc-301)
  (capacity truck-15 capacity-4)
  (at truck-16 city-loc-199)
  (capacity truck-16 capacity-2)
  (at truck-17 city-loc-205)
  (capacity truck-17 capacity-3)
  (at truck-18 city-loc-314)
  (capacity truck-18 capacity-2)
  (at truck-19 city-loc-131)
  (capacity truck-19 capacity-4)
  (at truck-20 city-loc-16)
  (capacity truck-20 capacity-2)
 )
 (:goal (and
  (at package-1 city-loc-274)
  (at package-2 city-loc-90)
  (at package-3 city-loc-106)
  (at package-4 city-loc-143)
  (at package-5 city-loc-162)
  (at package-6 city-loc-75)
  (at package-7 city-loc-44)
  (at package-8 city-loc-175)
  (at package-9 city-loc-205)
  (at package-10 city-loc-200)
  (at package-11 city-loc-274)
  (at package-12 city-loc-34)
  (at package-13 city-loc-185)
  (at package-14 city-loc-275)
  (at package-15 city-loc-110)
  (at package-16 city-loc-57)
  (at package-17 city-loc-309)
  (at package-18 city-loc-271)
  (at package-19 city-loc-248)
  (at package-20 city-loc-24)
  (at package-21 city-loc-162)
  (at package-22 city-loc-92)
  (at package-23 city-loc-162)
  (at package-24 city-loc-104)
  (at package-25 city-loc-288)
  (at package-26 city-loc-363)
  (at package-27 city-loc-38)
  (at package-28 city-loc-339)
  (at package-29 city-loc-364)
  (at package-30 city-loc-308)
  (at package-31 city-loc-199)
  (at package-32 city-loc-274)
  (at package-33 city-loc-280)
  (at package-34 city-loc-239)
  (at package-35 city-loc-14)
  (at package-36 city-loc-303)
  (at package-37 city-loc-265)
  (at package-38 city-loc-364)
  (at package-39 city-loc-78)
  (at package-40 city-loc-282)
  (at package-41 city-loc-131)
  (at package-42 city-loc-101)
  (at package-43 city-loc-61)
  (at package-44 city-loc-222)
  (at package-45 city-loc-275)
  (at package-46 city-loc-246)
  (at package-47 city-loc-193)
  (at package-48 city-loc-176)
  (at package-49 city-loc-61)
  (at package-50 city-loc-259)
  (at package-51 city-loc-186)
  (at package-52 city-loc-308)
  (at package-53 city-loc-314)
  (at package-54 city-loc-168)
  (at package-55 city-loc-165)
  (at package-56 city-loc-311)
  (at package-57 city-loc-219)
  (at package-58 city-loc-346)
  (at package-59 city-loc-31)
  (at package-60 city-loc-371)
  (at package-61 city-loc-29)
  (at package-62 city-loc-30)
  (at package-63 city-loc-154)
  (at package-64 city-loc-268)
  (at package-65 city-loc-174)
  (at package-66 city-loc-333)
  (at package-67 city-loc-334)
  (at package-68 city-loc-144)
  (at package-69 city-loc-58)
  (at package-70 city-loc-136)
  (at package-71 city-loc-348)
  (at package-72 city-loc-308)
  (at package-73 city-loc-319)
  (at package-74 city-loc-80)
  (at package-75 city-loc-140)
  (at package-76 city-loc-84)
  (at package-77 city-loc-350)
  (at package-78 city-loc-4)
  (at package-79 city-loc-332)
  (at package-80 city-loc-100)
  (at package-81 city-loc-324)
  (at package-82 city-loc-362)
  (at package-83 city-loc-221)
  (at package-84 city-loc-16)
  (at package-85 city-loc-237)
  (at package-86 city-loc-232)
  (at package-87 city-loc-268)
  (at package-88 city-loc-157)
  (at package-89 city-loc-289)
  (at package-90 city-loc-131)
  (at package-91 city-loc-105)
  (at package-92 city-loc-300)
  (at package-93 city-loc-303)
  (at package-94 city-loc-16)
  (at package-95 city-loc-175)
  (at package-96 city-loc-57)
  (at package-97 city-loc-47)
  (at package-98 city-loc-8)
  (at package-99 city-loc-81)
  (at package-100 city-loc-15)
  (at package-101 city-loc-6)
  (at package-102 city-loc-286)
  (at package-103 city-loc-240)
  (at package-104 city-loc-174)
  (at package-105 city-loc-102)
  (at package-106 city-loc-258)
  (at package-107 city-loc-127)
  (at package-108 city-loc-317)
  (at package-109 city-loc-312)
  (at package-110 city-loc-257)
  (at package-111 city-loc-9)
  (at package-112 city-loc-283)
  (at package-113 city-loc-373)
  (at package-114 city-loc-337)
  (at package-115 city-loc-104)
  (at package-116 city-loc-336)
  (at package-117 city-loc-371)
  (at package-118 city-loc-240)
  (at package-119 city-loc-348)
  (at package-120 city-loc-350)
  (at package-121 city-loc-114)
  (at package-122 city-loc-19)
  (at package-123 city-loc-75)
  (at package-124 city-loc-268)
  (at package-125 city-loc-173)
  (at package-126 city-loc-7)
  (at package-127 city-loc-256)
  (at package-128 city-loc-307)
  (at package-129 city-loc-344)
  (at package-130 city-loc-113)
  (at package-131 city-loc-26)
  (at package-132 city-loc-55)
  (at package-133 city-loc-302)
  (at package-134 city-loc-165)
  (at package-135 city-loc-301)
  (at package-136 city-loc-46)
  (at package-137 city-loc-64)
  (at package-138 city-loc-204)
  (at package-139 city-loc-313)
  (at package-140 city-loc-275)
  (at package-141 city-loc-315)
  (at package-142 city-loc-131)
  (at package-143 city-loc-232)
  (at package-144 city-loc-5)
  (at package-145 city-loc-333)
  (at package-146 city-loc-79)
  (at package-147 city-loc-27)
  (at package-148 city-loc-165)
  (at package-149 city-loc-233)
  (at package-150 city-loc-237)
  (at package-151 city-loc-302)
  (at package-152 city-loc-4)
  (at package-153 city-loc-195)
  (at package-154 city-loc-23)
  (at package-155 city-loc-365)
  (at package-156 city-loc-50)
  (at package-157 city-loc-172)
  (at package-158 city-loc-324)
  (at package-159 city-loc-150)
  (at package-160 city-loc-219)
  (at package-161 city-loc-266)
  (at package-162 city-loc-273)
  (at package-163 city-loc-370)
  (at package-164 city-loc-110)
  (at package-165 city-loc-49)
  (at package-166 city-loc-112)
  (at package-167 city-loc-113)
  (at package-168 city-loc-230)
  (at package-169 city-loc-346)
  (at package-170 city-loc-235)
  (at package-171 city-loc-225)
  (at package-172 city-loc-352)
  (at package-173 city-loc-340)
  (at package-174 city-loc-137)
  (at package-175 city-loc-185)
  (at package-176 city-loc-272)
  (at package-177 city-loc-342)
  (at package-178 city-loc-47)
  (at package-179 city-loc-325)
  (at package-180 city-loc-346)
  (at package-181 city-loc-68)
  (at package-182 city-loc-240)
  (at package-183 city-loc-9)
  (at package-184 city-loc-40)
  (at package-185 city-loc-227)
  (at package-186 city-loc-319)
  (at package-187 city-loc-19)
  (at package-188 city-loc-134)
  (at package-189 city-loc-218)
  (at package-190 city-loc-139)
  (at package-191 city-loc-155)
  (at package-192 city-loc-44)
  (at package-193 city-loc-45)
  (at package-194 city-loc-164)
  (at package-195 city-loc-233)
  (at package-196 city-loc-190)
  (at package-197 city-loc-254)
  (at package-198 city-loc-238)
  (at package-199 city-loc-332)
  (at package-200 city-loc-193)
  (at package-201 city-loc-279)
  (at package-202 city-loc-295)
  (at package-203 city-loc-57)
  (at package-204 city-loc-305)
  (at package-205 city-loc-278)
  (at package-206 city-loc-321)
  (at package-207 city-loc-328)
  (at package-208 city-loc-210)
  (at package-209 city-loc-234)
  (at package-210 city-loc-26)
  (at package-211 city-loc-102)
  (at package-212 city-loc-2)
  (at package-213 city-loc-246)
  (at package-214 city-loc-255)
  (at package-215 city-loc-71)
  (at package-216 city-loc-94)
  (at package-217 city-loc-346)
  (at package-218 city-loc-147)
  (at package-219 city-loc-333)
  (at package-220 city-loc-139)
  (at package-221 city-loc-345)
  (at package-222 city-loc-218)
  (at package-223 city-loc-358)
  (at package-224 city-loc-47)
  (at package-225 city-loc-154)
  (at package-226 city-loc-337)
  (at package-227 city-loc-229)
  (at package-228 city-loc-346)
  (at package-229 city-loc-65)
  (at package-230 city-loc-69)
  (at package-231 city-loc-195)
  (at package-232 city-loc-314)
  (at package-233 city-loc-237)
  (at package-234 city-loc-113)
  (at package-235 city-loc-200)
  (at package-236 city-loc-6)
  (at package-237 city-loc-146)
  (at package-238 city-loc-89)
  (at package-239 city-loc-212)
  (at package-240 city-loc-42)
  (at package-241 city-loc-204)
  (at package-242 city-loc-248)
  (at package-243 city-loc-173)
  (at package-244 city-loc-269)
  (at package-245 city-loc-153)
  (at package-246 city-loc-89)
  (at package-247 city-loc-235)
  (at package-248 city-loc-128)
  (at package-249 city-loc-211)
  (at package-250 city-loc-221)
  (at package-251 city-loc-334)
  (at package-252 city-loc-67)
  (at package-253 city-loc-324)
  (at package-254 city-loc-115)
  (at package-255 city-loc-84)
  (at package-256 city-loc-253)
  (at package-257 city-loc-127)
  (at package-258 city-loc-245)
  (at package-259 city-loc-365)
  (at package-260 city-loc-29)
  (at package-261 city-loc-192)
  (at package-262 city-loc-57)
  (at package-263 city-loc-56)
  (at package-264 city-loc-239)
  (at package-265 city-loc-58)
  (at package-266 city-loc-369)
  (at package-267 city-loc-265)
  (at package-268 city-loc-99)
  (at package-269 city-loc-54)
  (at package-270 city-loc-311)
  (at package-271 city-loc-145)
  (at package-272 city-loc-369)
  (at package-273 city-loc-114)
  (at package-274 city-loc-90)
  (at package-275 city-loc-116)
  (at package-276 city-loc-219)
  (at package-277 city-loc-292)
  (at package-278 city-loc-37)
  (at package-279 city-loc-372)
  (at package-280 city-loc-237)
  (at package-281 city-loc-265)
  (at package-282 city-loc-169)
  (at package-283 city-loc-152)
  (at package-284 city-loc-311)
  (at package-285 city-loc-102)
  (at package-286 city-loc-135)
  (at package-287 city-loc-185)
  (at package-288 city-loc-306)
  (at package-289 city-loc-229)
  (at package-290 city-loc-169)
  (at package-291 city-loc-59)
  (at package-292 city-loc-41)
  (at package-293 city-loc-142)
  (at package-294 city-loc-144)
  (at package-295 city-loc-239)
  (at package-296 city-loc-163)
  (at package-297 city-loc-71)
  (at package-298 city-loc-174)
  (at package-299 city-loc-222)
  (at package-300 city-loc-280)
  (at package-301 city-loc-233)
  (at package-302 city-loc-262)
  (at package-303 city-loc-2)
  (at package-304 city-loc-216)
  (at package-305 city-loc-249)
  (at package-306 city-loc-264)
  (at package-307 city-loc-345)
  (at package-308 city-loc-109)
  (at package-309 city-loc-253)
  (at package-310 city-loc-358)
  (at package-311 city-loc-37)
  (at package-312 city-loc-308)
  (at package-313 city-loc-127)
  (at package-314 city-loc-33)
  (at package-315 city-loc-250)
  (at package-316 city-loc-333)
  (at package-317 city-loc-22)
  (at package-318 city-loc-93)
  (at package-319 city-loc-13)
  (at package-320 city-loc-313)
  (at package-321 city-loc-49)
  (at package-322 city-loc-359)
  (at package-323 city-loc-336)
  (at package-324 city-loc-280)
  (at package-325 city-loc-191)
  (at package-326 city-loc-322)
  (at package-327 city-loc-328)
  (at package-328 city-loc-355)
  (at package-329 city-loc-204)
  (at package-330 city-loc-57)
  (at package-331 city-loc-157)
  (at package-332 city-loc-243)
  (at package-333 city-loc-338)
  (at package-334 city-loc-326)
  (at package-335 city-loc-256)
  (at package-336 city-loc-11)
  (at package-337 city-loc-76)
  (at package-338 city-loc-44)
  (at package-339 city-loc-321)
  (at package-340 city-loc-94)
  (at package-341 city-loc-299)
  (at package-342 city-loc-199)
  (at package-343 city-loc-174)
  (at package-344 city-loc-239)
  (at package-345 city-loc-275)
  (at package-346 city-loc-221)
  (at package-347 city-loc-315)
  (at package-348 city-loc-39)
  (at package-349 city-loc-174)
  (at package-350 city-loc-275)
  (at package-351 city-loc-314)
  (at package-352 city-loc-116)
  (at package-353 city-loc-216)
  (at package-354 city-loc-270)
  (at package-355 city-loc-171)
  (at package-356 city-loc-293)
  (at package-357 city-loc-78)
  (at package-358 city-loc-264)
  (at package-359 city-loc-142)
  (at package-360 city-loc-149)
  (at package-361 city-loc-12)
  (at package-362 city-loc-252)
  (at package-363 city-loc-27)
  (at package-364 city-loc-83)
  (at package-365 city-loc-314)
  (at package-366 city-loc-360)
  (at package-367 city-loc-103)
  (at package-368 city-loc-89)
  (at package-369 city-loc-158)
  (at package-370 city-loc-265)
  (at package-371 city-loc-263)
  (at package-372 city-loc-126)
  (at package-373 city-loc-87)
  (at package-374 city-loc-137)
  (at package-375 city-loc-197)
 ))
 (:metric minimize (total-cost))
)
