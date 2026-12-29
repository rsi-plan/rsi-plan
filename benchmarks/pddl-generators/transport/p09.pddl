; Transport city-sequential-428nodes-1000size-3degree-100mindistance-23trucks-428packages-9seed

(define (problem transport-city-sequential-428nodes-1000size-3degree-100mindistance-23trucks-428packages-9seed)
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
  city-loc-376 - location
  city-loc-377 - location
  city-loc-378 - location
  city-loc-379 - location
  city-loc-380 - location
  city-loc-381 - location
  city-loc-382 - location
  city-loc-383 - location
  city-loc-384 - location
  city-loc-385 - location
  city-loc-386 - location
  city-loc-387 - location
  city-loc-388 - location
  city-loc-389 - location
  city-loc-390 - location
  city-loc-391 - location
  city-loc-392 - location
  city-loc-393 - location
  city-loc-394 - location
  city-loc-395 - location
  city-loc-396 - location
  city-loc-397 - location
  city-loc-398 - location
  city-loc-399 - location
  city-loc-400 - location
  city-loc-401 - location
  city-loc-402 - location
  city-loc-403 - location
  city-loc-404 - location
  city-loc-405 - location
  city-loc-406 - location
  city-loc-407 - location
  city-loc-408 - location
  city-loc-409 - location
  city-loc-410 - location
  city-loc-411 - location
  city-loc-412 - location
  city-loc-413 - location
  city-loc-414 - location
  city-loc-415 - location
  city-loc-416 - location
  city-loc-417 - location
  city-loc-418 - location
  city-loc-419 - location
  city-loc-420 - location
  city-loc-421 - location
  city-loc-422 - location
  city-loc-423 - location
  city-loc-424 - location
  city-loc-425 - location
  city-loc-426 - location
  city-loc-427 - location
  city-loc-428 - location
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
  truck-21 - vehicle
  truck-22 - vehicle
  truck-23 - vehicle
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
  package-376 - package
  package-377 - package
  package-378 - package
  package-379 - package
  package-380 - package
  package-381 - package
  package-382 - package
  package-383 - package
  package-384 - package
  package-385 - package
  package-386 - package
  package-387 - package
  package-388 - package
  package-389 - package
  package-390 - package
  package-391 - package
  package-392 - package
  package-393 - package
  package-394 - package
  package-395 - package
  package-396 - package
  package-397 - package
  package-398 - package
  package-399 - package
  package-400 - package
  package-401 - package
  package-402 - package
  package-403 - package
  package-404 - package
  package-405 - package
  package-406 - package
  package-407 - package
  package-408 - package
  package-409 - package
  package-410 - package
  package-411 - package
  package-412 - package
  package-413 - package
  package-414 - package
  package-415 - package
  package-416 - package
  package-417 - package
  package-418 - package
  package-419 - package
  package-420 - package
  package-421 - package
  package-422 - package
  package-423 - package
  package-424 - package
  package-425 - package
  package-426 - package
  package-427 - package
  package-428 - package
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
  ; 686,2226 -> 886,2237
  (road city-loc-7 city-loc-6)
  (= (road-length city-loc-7 city-loc-6) 20)
  ; 886,2237 -> 686,2226
  (road city-loc-6 city-loc-7)
  (= (road-length city-loc-6 city-loc-7) 20)
  ; 581,2496 -> 416,2605
  (road city-loc-21 city-loc-11)
  (= (road-length city-loc-21 city-loc-11) 20)
  ; 416,2605 -> 581,2496
  (road city-loc-11 city-loc-21)
  (= (road-length city-loc-11 city-loc-21) 20)
  ; 366,3195 -> 486,3166
  (road city-loc-23 city-loc-8)
  (= (road-length city-loc-23 city-loc-8) 13)
  ; 486,3166 -> 366,3195
  (road city-loc-8 city-loc-23)
  (= (road-length city-loc-8 city-loc-23) 13)
  ; 2843,2060 -> 2840,2250
  (road city-loc-25 city-loc-1)
  (= (road-length city-loc-25 city-loc-1) 19)
  ; 2840,2250 -> 2843,2060
  (road city-loc-1 city-loc-25)
  (= (road-length city-loc-1 city-loc-25) 19)
  ; 2532,1514 -> 2576,1405
  (road city-loc-26 city-loc-9)
  (= (road-length city-loc-26 city-loc-9) 12)
  ; 2576,1405 -> 2532,1514
  (road city-loc-9 city-loc-26)
  (= (road-length city-loc-9 city-loc-26) 12)
  ; 1318,534 -> 1201,647
  (road city-loc-27 city-loc-3)
  (= (road-length city-loc-27 city-loc-3) 17)
  ; 1201,647 -> 1318,534
  (road city-loc-3 city-loc-27)
  (= (road-length city-loc-3 city-loc-27) 17)
  ; 683,2926 -> 636,2827
  (road city-loc-31 city-loc-5)
  (= (road-length city-loc-31 city-loc-5) 11)
  ; 636,2827 -> 683,2926
  (road city-loc-5 city-loc-31)
  (= (road-length city-loc-5 city-loc-31) 11)
  ; 326,1592 -> 482,1577
  (road city-loc-32 city-loc-13)
  (= (road-length city-loc-32 city-loc-13) 16)
  ; 482,1577 -> 326,1592
  (road city-loc-13 city-loc-32)
  (= (road-length city-loc-13 city-loc-32) 16)
  ; 1423,526 -> 1318,534
  (road city-loc-36 city-loc-27)
  (= (road-length city-loc-36 city-loc-27) 11)
  ; 1318,534 -> 1423,526
  (road city-loc-27 city-loc-36)
  (= (road-length city-loc-27 city-loc-36) 11)
  ; 1365,216 -> 1450,310
  (road city-loc-38 city-loc-18)
  (= (road-length city-loc-38 city-loc-18) 13)
  ; 1450,310 -> 1365,216
  (road city-loc-18 city-loc-38)
  (= (road-length city-loc-18 city-loc-38) 13)
  ; 607,1236 -> 555,1032
  (road city-loc-39 city-loc-34)
  (= (road-length city-loc-39 city-loc-34) 22)
  ; 555,1032 -> 607,1236
  (road city-loc-34 city-loc-39)
  (= (road-length city-loc-34 city-loc-39) 22)
  ; 885,3252 -> 857,3093
  (road city-loc-42 city-loc-37)
  (= (road-length city-loc-42 city-loc-37) 17)
  ; 857,3093 -> 885,3252
  (road city-loc-37 city-loc-42)
  (= (road-length city-loc-37 city-loc-42) 17)
  ; 2362,2697 -> 2327,2808
  (road city-loc-46 city-loc-24)
  (= (road-length city-loc-46 city-loc-24) 12)
  ; 2327,2808 -> 2362,2697
  (road city-loc-24 city-loc-46)
  (= (road-length city-loc-24 city-loc-46) 12)
  ; 1311,324 -> 1450,310
  (road city-loc-49 city-loc-18)
  (= (road-length city-loc-49 city-loc-18) 14)
  ; 1450,310 -> 1311,324
  (road city-loc-18 city-loc-49)
  (= (road-length city-loc-18 city-loc-49) 14)
  ; 1311,324 -> 1318,534
  (road city-loc-49 city-loc-27)
  (= (road-length city-loc-49 city-loc-27) 21)
  ; 1318,534 -> 1311,324
  (road city-loc-27 city-loc-49)
  (= (road-length city-loc-27 city-loc-49) 21)
  ; 1311,324 -> 1365,216
  (road city-loc-49 city-loc-38)
  (= (road-length city-loc-49 city-loc-38) 13)
  ; 1365,216 -> 1311,324
  (road city-loc-38 city-loc-49)
  (= (road-length city-loc-38 city-loc-49) 13)
  ; 2402,2988 -> 2327,2808
  (road city-loc-50 city-loc-24)
  (= (road-length city-loc-50 city-loc-24) 20)
  ; 2327,2808 -> 2402,2988
  (road city-loc-24 city-loc-50)
  (= (road-length city-loc-24 city-loc-50) 20)
  ; 2950,2307 -> 2840,2250
  (road city-loc-51 city-loc-1)
  (= (road-length city-loc-51 city-loc-1) 13)
  ; 2840,2250 -> 2950,2307
  (road city-loc-1 city-loc-51)
  (= (road-length city-loc-1 city-loc-51) 13)
  ; 1391,1927 -> 1237,1902
  (road city-loc-54 city-loc-30)
  (= (road-length city-loc-54 city-loc-30) 16)
  ; 1237,1902 -> 1391,1927
  (road city-loc-30 city-loc-54)
  (= (road-length city-loc-30 city-loc-54) 16)
  ; 2585,2528 -> 2436,2407
  (road city-loc-57 city-loc-10)
  (= (road-length city-loc-57 city-loc-10) 20)
  ; 2436,2407 -> 2585,2528
  (road city-loc-10 city-loc-57)
  (= (road-length city-loc-10 city-loc-57) 20)
  ; 2585,2528 -> 2629,2699
  (road city-loc-57 city-loc-28)
  (= (road-length city-loc-57 city-loc-28) 18)
  ; 2629,2699 -> 2585,2528
  (road city-loc-28 city-loc-57)
  (= (road-length city-loc-28 city-loc-57) 18)
  ; 520,462 -> 631,314
  (road city-loc-59 city-loc-29)
  (= (road-length city-loc-59 city-loc-29) 19)
  ; 631,314 -> 520,462
  (road city-loc-29 city-loc-59)
  (= (road-length city-loc-29 city-loc-59) 19)
  ; 1530,746 -> 1631,733
  (road city-loc-60 city-loc-58)
  (= (road-length city-loc-60 city-loc-58) 11)
  ; 1631,733 -> 1530,746
  (road city-loc-58 city-loc-60)
  (= (road-length city-loc-58 city-loc-60) 11)
  ; 245,20 -> 397,8
  (road city-loc-62 city-loc-14)
  (= (road-length city-loc-62 city-loc-14) 16)
  ; 397,8 -> 245,20
  (road city-loc-14 city-loc-62)
  (= (road-length city-loc-14 city-loc-62) 16)
  ; 1629,500 -> 1423,526
  (road city-loc-63 city-loc-36)
  (= (road-length city-loc-63 city-loc-36) 21)
  ; 1423,526 -> 1629,500
  (road city-loc-36 city-loc-63)
  (= (road-length city-loc-36 city-loc-63) 21)
  ; 1853,2045 -> 1775,2110
  (road city-loc-67 city-loc-12)
  (= (road-length city-loc-67 city-loc-12) 11)
  ; 1775,2110 -> 1853,2045
  (road city-loc-12 city-loc-67)
  (= (road-length city-loc-12 city-loc-67) 11)
  ; 1664,600 -> 1631,733
  (road city-loc-70 city-loc-58)
  (= (road-length city-loc-70 city-loc-58) 14)
  ; 1631,733 -> 1664,600
  (road city-loc-58 city-loc-70)
  (= (road-length city-loc-58 city-loc-70) 14)
  ; 1664,600 -> 1530,746
  (road city-loc-70 city-loc-60)
  (= (road-length city-loc-70 city-loc-60) 20)
  ; 1530,746 -> 1664,600
  (road city-loc-60 city-loc-70)
  (= (road-length city-loc-60 city-loc-70) 20)
  ; 1664,600 -> 1629,500
  (road city-loc-70 city-loc-63)
  (= (road-length city-loc-70 city-loc-63) 11)
  ; 1629,500 -> 1664,600
  (road city-loc-63 city-loc-70)
  (= (road-length city-loc-63 city-loc-70) 11)
  ; 744,1098 -> 555,1032
  (road city-loc-71 city-loc-34)
  (= (road-length city-loc-71 city-loc-34) 20)
  ; 555,1032 -> 744,1098
  (road city-loc-34 city-loc-71)
  (= (road-length city-loc-34 city-loc-71) 20)
  ; 744,1098 -> 607,1236
  (road city-loc-71 city-loc-39)
  (= (road-length city-loc-71 city-loc-39) 20)
  ; 607,1236 -> 744,1098
  (road city-loc-39 city-loc-71)
  (= (road-length city-loc-39 city-loc-71) 20)
  ; 2504,1623 -> 2532,1514
  (road city-loc-73 city-loc-26)
  (= (road-length city-loc-73 city-loc-26) 12)
  ; 2532,1514 -> 2504,1623
  (road city-loc-26 city-loc-73)
  (= (road-length city-loc-26 city-loc-73) 12)
  ; 1952,1921 -> 1853,2045
  (road city-loc-77 city-loc-67)
  (= (road-length city-loc-77 city-loc-67) 16)
  ; 1853,2045 -> 1952,1921
  (road city-loc-67 city-loc-77)
  (= (road-length city-loc-67 city-loc-77) 16)
  ; 1952,1921 -> 1970,1805
  (road city-loc-77 city-loc-72)
  (= (road-length city-loc-77 city-loc-72) 12)
  ; 1970,1805 -> 1952,1921
  (road city-loc-72 city-loc-77)
  (= (road-length city-loc-72 city-loc-77) 12)
  ; 1552,2896 -> 1447,2880
  (road city-loc-78 city-loc-40)
  (= (road-length city-loc-78 city-loc-40) 11)
  ; 1447,2880 -> 1552,2896
  (road city-loc-40 city-loc-78)
  (= (road-length city-loc-40 city-loc-78) 11)
  ; 381,674 -> 385,807
  (road city-loc-80 city-loc-64)
  (= (road-length city-loc-80 city-loc-64) 14)
  ; 385,807 -> 381,674
  (road city-loc-64 city-loc-80)
  (= (road-length city-loc-64 city-loc-80) 14)
  ; 2654,2383 -> 2585,2528
  (road city-loc-82 city-loc-57)
  (= (road-length city-loc-82 city-loc-57) 17)
  ; 2585,2528 -> 2654,2383
  (road city-loc-57 city-loc-82)
  (= (road-length city-loc-57 city-loc-82) 17)
  ; 2922,757 -> 3104,826
  (road city-loc-87 city-loc-65)
  (= (road-length city-loc-87 city-loc-65) 20)
  ; 3104,826 -> 2922,757
  (road city-loc-65 city-loc-87)
  (= (road-length city-loc-65 city-loc-87) 20)
  ; 2922,757 -> 2773,626
  (road city-loc-87 city-loc-86)
  (= (road-length city-loc-87 city-loc-86) 20)
  ; 2773,626 -> 2922,757
  (road city-loc-86 city-loc-87)
  (= (road-length city-loc-86 city-loc-87) 20)
  ; 1699,2759 -> 1552,2896
  (road city-loc-88 city-loc-78)
  (= (road-length city-loc-88 city-loc-78) 21)
  ; 1552,2896 -> 1699,2759
  (road city-loc-78 city-loc-88)
  (= (road-length city-loc-78 city-loc-88) 21)
  ; 1094,1825 -> 1237,1902
  (road city-loc-89 city-loc-30)
  (= (road-length city-loc-89 city-loc-30) 17)
  ; 1237,1902 -> 1094,1825
  (road city-loc-30 city-loc-89)
  (= (road-length city-loc-30 city-loc-89) 17)
  ; 1760,360 -> 1733,223
  (road city-loc-90 city-loc-47)
  (= (road-length city-loc-90 city-loc-47) 14)
  ; 1733,223 -> 1760,360
  (road city-loc-47 city-loc-90)
  (= (road-length city-loc-47 city-loc-90) 14)
  ; 1760,360 -> 1629,500
  (road city-loc-90 city-loc-63)
  (= (road-length city-loc-90 city-loc-63) 20)
  ; 1629,500 -> 1760,360
  (road city-loc-63 city-loc-90)
  (= (road-length city-loc-63 city-loc-90) 20)
  ; 1187,1546 -> 994,1524
  (road city-loc-92 city-loc-84)
  (= (road-length city-loc-92 city-loc-84) 20)
  ; 994,1524 -> 1187,1546
  (road city-loc-84 city-loc-92)
  (= (road-length city-loc-84 city-loc-92) 20)
  ; 1103,1447 -> 994,1524
  (road city-loc-96 city-loc-84)
  (= (road-length city-loc-96 city-loc-84) 14)
  ; 994,1524 -> 1103,1447
  (road city-loc-84 city-loc-96)
  (= (road-length city-loc-84 city-loc-96) 14)
  ; 1103,1447 -> 1187,1546
  (road city-loc-96 city-loc-92)
  (= (road-length city-loc-96 city-loc-92) 13)
  ; 1187,1546 -> 1103,1447
  (road city-loc-92 city-loc-96)
  (= (road-length city-loc-92 city-loc-96) 13)
  ; 1777,72 -> 1733,223
  (road city-loc-97 city-loc-47)
  (= (road-length city-loc-97 city-loc-47) 16)
  ; 1733,223 -> 1777,72
  (road city-loc-47 city-loc-97)
  (= (road-length city-loc-47 city-loc-97) 16)
  ; 3045,401 -> 3239,315
  (road city-loc-99 city-loc-85)
  (= (road-length city-loc-99 city-loc-85) 22)
  ; 3239,315 -> 3045,401
  (road city-loc-85 city-loc-99)
  (= (road-length city-loc-85 city-loc-99) 22)
  ; 313,133 -> 397,8
  (road city-loc-101 city-loc-14)
  (= (road-length city-loc-101 city-loc-14) 16)
  ; 397,8 -> 313,133
  (road city-loc-14 city-loc-101)
  (= (road-length city-loc-14 city-loc-101) 16)
  ; 313,133 -> 245,20
  (road city-loc-101 city-loc-62)
  (= (road-length city-loc-101 city-loc-62) 14)
  ; 245,20 -> 313,133
  (road city-loc-62 city-loc-101)
  (= (road-length city-loc-62 city-loc-101) 14)
  ; 1051,3297 -> 885,3252
  (road city-loc-102 city-loc-42)
  (= (road-length city-loc-102 city-loc-42) 18)
  ; 885,3252 -> 1051,3297
  (road city-loc-42 city-loc-102)
  (= (road-length city-loc-42 city-loc-102) 18)
  ; 3225,720 -> 3104,826
  (road city-loc-104 city-loc-65)
  (= (road-length city-loc-104 city-loc-65) 17)
  ; 3104,826 -> 3225,720
  (road city-loc-65 city-loc-104)
  (= (road-length city-loc-65 city-loc-104) 17)
  ; 3067,1001 -> 3104,826
  (road city-loc-105 city-loc-65)
  (= (road-length city-loc-105 city-loc-65) 18)
  ; 3104,826 -> 3067,1001
  (road city-loc-65 city-loc-105)
  (= (road-length city-loc-65 city-loc-105) 18)
  ; 308,308 -> 313,133
  (road city-loc-106 city-loc-101)
  (= (road-length city-loc-106 city-loc-101) 18)
  ; 313,133 -> 308,308
  (road city-loc-101 city-loc-106)
  (= (road-length city-loc-101 city-loc-106) 18)
  ; 1109,1323 -> 1231,1249
  (road city-loc-107 city-loc-20)
  (= (road-length city-loc-107 city-loc-20) 15)
  ; 1231,1249 -> 1109,1323
  (road city-loc-20 city-loc-107)
  (= (road-length city-loc-20 city-loc-107) 15)
  ; 1109,1323 -> 1103,1447
  (road city-loc-107 city-loc-96)
  (= (road-length city-loc-107 city-loc-96) 13)
  ; 1103,1447 -> 1109,1323
  (road city-loc-96 city-loc-107)
  (= (road-length city-loc-96 city-loc-107) 13)
  ; 1284,1998 -> 1237,1902
  (road city-loc-110 city-loc-30)
  (= (road-length city-loc-110 city-loc-30) 11)
  ; 1237,1902 -> 1284,1998
  (road city-loc-30 city-loc-110)
  (= (road-length city-loc-30 city-loc-110) 11)
  ; 1284,1998 -> 1391,1927
  (road city-loc-110 city-loc-54)
  (= (road-length city-loc-110 city-loc-54) 13)
  ; 1391,1927 -> 1284,1998
  (road city-loc-54 city-loc-110)
  (= (road-length city-loc-54 city-loc-110) 13)
  ; 2891,3139 -> 2708,3213
  (road city-loc-111 city-loc-43)
  (= (road-length city-loc-111 city-loc-43) 20)
  ; 2708,3213 -> 2891,3139
  (road city-loc-43 city-loc-111)
  (= (road-length city-loc-43 city-loc-111) 20)
  ; 2891,3139 -> 3054,3019
  (road city-loc-111 city-loc-94)
  (= (road-length city-loc-111 city-loc-94) 21)
  ; 3054,3019 -> 2891,3139
  (road city-loc-94 city-loc-111)
  (= (road-length city-loc-94 city-loc-111) 21)
  ; 339,1064 -> 312,1232
  (road city-loc-112 city-loc-81)
  (= (road-length city-loc-112 city-loc-81) 17)
  ; 312,1232 -> 339,1064
  (road city-loc-81 city-loc-112)
  (= (road-length city-loc-81 city-loc-112) 17)
  ; 251,1137 -> 312,1232
  (road city-loc-113 city-loc-81)
  (= (road-length city-loc-113 city-loc-81) 12)
  ; 312,1232 -> 251,1137
  (road city-loc-81 city-loc-113)
  (= (road-length city-loc-81 city-loc-113) 12)
  ; 251,1137 -> 339,1064
  (road city-loc-113 city-loc-112)
  (= (road-length city-loc-113 city-loc-112) 12)
  ; 339,1064 -> 251,1137
  (road city-loc-112 city-loc-113)
  (= (road-length city-loc-112 city-loc-113) 12)
  ; 1830,2599 -> 1699,2759
  (road city-loc-114 city-loc-88)
  (= (road-length city-loc-114 city-loc-88) 21)
  ; 1699,2759 -> 1830,2599
  (road city-loc-88 city-loc-114)
  (= (road-length city-loc-88 city-loc-114) 21)
  ; 2728,2273 -> 2840,2250
  (road city-loc-115 city-loc-1)
  (= (road-length city-loc-115 city-loc-1) 12)
  ; 2840,2250 -> 2728,2273
  (road city-loc-1 city-loc-115)
  (= (road-length city-loc-1 city-loc-115) 12)
  ; 2728,2273 -> 2654,2383
  (road city-loc-115 city-loc-82)
  (= (road-length city-loc-115 city-loc-82) 14)
  ; 2654,2383 -> 2728,2273
  (road city-loc-82 city-loc-115)
  (= (road-length city-loc-82 city-loc-115) 14)
  ; 2584,3219 -> 2708,3213
  (road city-loc-116 city-loc-43)
  (= (road-length city-loc-116 city-loc-43) 13)
  ; 2708,3213 -> 2584,3219
  (road city-loc-43 city-loc-116)
  (= (road-length city-loc-43 city-loc-116) 13)
  ; 2319,3044 -> 2402,2988
  (road city-loc-117 city-loc-50)
  (= (road-length city-loc-117 city-loc-50) 10)
  ; 2402,2988 -> 2319,3044
  (road city-loc-50 city-loc-117)
  (= (road-length city-loc-50 city-loc-117) 10)
  ; 2982,256 -> 3045,401
  (road city-loc-120 city-loc-99)
  (= (road-length city-loc-120 city-loc-99) 16)
  ; 3045,401 -> 2982,256
  (road city-loc-99 city-loc-120)
  (= (road-length city-loc-99 city-loc-120) 16)
  ; 449,1195 -> 555,1032
  (road city-loc-121 city-loc-34)
  (= (road-length city-loc-121 city-loc-34) 20)
  ; 555,1032 -> 449,1195
  (road city-loc-34 city-loc-121)
  (= (road-length city-loc-34 city-loc-121) 20)
  ; 449,1195 -> 607,1236
  (road city-loc-121 city-loc-39)
  (= (road-length city-loc-121 city-loc-39) 17)
  ; 607,1236 -> 449,1195
  (road city-loc-39 city-loc-121)
  (= (road-length city-loc-39 city-loc-121) 17)
  ; 449,1195 -> 312,1232
  (road city-loc-121 city-loc-81)
  (= (road-length city-loc-121 city-loc-81) 15)
  ; 312,1232 -> 449,1195
  (road city-loc-81 city-loc-121)
  (= (road-length city-loc-81 city-loc-121) 15)
  ; 449,1195 -> 339,1064
  (road city-loc-121 city-loc-112)
  (= (road-length city-loc-121 city-loc-112) 18)
  ; 339,1064 -> 449,1195
  (road city-loc-112 city-loc-121)
  (= (road-length city-loc-112 city-loc-121) 18)
  ; 449,1195 -> 251,1137
  (road city-loc-121 city-loc-113)
  (= (road-length city-loc-121 city-loc-113) 21)
  ; 251,1137 -> 449,1195
  (road city-loc-113 city-loc-121)
  (= (road-length city-loc-113 city-loc-121) 21)
  ; 1609,3027 -> 1552,2896
  (road city-loc-123 city-loc-78)
  (= (road-length city-loc-123 city-loc-78) 15)
  ; 1552,2896 -> 1609,3027
  (road city-loc-78 city-loc-123)
  (= (road-length city-loc-78 city-loc-123) 15)
  ; 1847,665 -> 1664,600
  (road city-loc-124 city-loc-70)
  (= (road-length city-loc-124 city-loc-70) 20)
  ; 1664,600 -> 1847,665
  (road city-loc-70 city-loc-124)
  (= (road-length city-loc-70 city-loc-124) 20)
  ; 1847,665 -> 2012,584
  (road city-loc-124 city-loc-76)
  (= (road-length city-loc-124 city-loc-76) 19)
  ; 2012,584 -> 1847,665
  (road city-loc-76 city-loc-124)
  (= (road-length city-loc-76 city-loc-124) 19)
  ; 1983,2190 -> 2143,2293
  (road city-loc-125 city-loc-33)
  (= (road-length city-loc-125 city-loc-33) 19)
  ; 2143,2293 -> 1983,2190
  (road city-loc-33 city-loc-125)
  (= (road-length city-loc-33 city-loc-125) 19)
  ; 1983,2190 -> 1912,2348
  (road city-loc-125 city-loc-44)
  (= (road-length city-loc-125 city-loc-44) 18)
  ; 1912,2348 -> 1983,2190
  (road city-loc-44 city-loc-125)
  (= (road-length city-loc-44 city-loc-125) 18)
  ; 1983,2190 -> 1853,2045
  (road city-loc-125 city-loc-67)
  (= (road-length city-loc-125 city-loc-67) 20)
  ; 1853,2045 -> 1983,2190
  (road city-loc-67 city-loc-125)
  (= (road-length city-loc-67 city-loc-125) 20)
  ; 32,3116 -> 156,3284
  (road city-loc-126 city-loc-15)
  (= (road-length city-loc-126 city-loc-15) 21)
  ; 156,3284 -> 32,3116
  (road city-loc-15 city-loc-126)
  (= (road-length city-loc-15 city-loc-126) 21)
  ; 2247,2473 -> 2436,2407
  (road city-loc-129 city-loc-10)
  (= (road-length city-loc-129 city-loc-10) 20)
  ; 2436,2407 -> 2247,2473
  (road city-loc-10 city-loc-129)
  (= (road-length city-loc-10 city-loc-129) 20)
  ; 2247,2473 -> 2143,2293
  (road city-loc-129 city-loc-33)
  (= (road-length city-loc-129 city-loc-33) 21)
  ; 2143,2293 -> 2247,2473
  (road city-loc-33 city-loc-129)
  (= (road-length city-loc-33 city-loc-129) 21)
  ; 343,2694 -> 416,2605
  (road city-loc-132 city-loc-11)
  (= (road-length city-loc-132 city-loc-11) 12)
  ; 416,2605 -> 343,2694
  (road city-loc-11 city-loc-132)
  (= (road-length city-loc-11 city-loc-132) 12)
  ; 285,638 -> 385,807
  (road city-loc-133 city-loc-64)
  (= (road-length city-loc-133 city-loc-64) 20)
  ; 385,807 -> 285,638
  (road city-loc-64 city-loc-133)
  (= (road-length city-loc-64 city-loc-133) 20)
  ; 285,638 -> 381,674
  (road city-loc-133 city-loc-80)
  (= (road-length city-loc-133 city-loc-80) 11)
  ; 381,674 -> 285,638
  (road city-loc-80 city-loc-133)
  (= (road-length city-loc-80 city-loc-133) 11)
  ; 2123,450 -> 2012,584
  (road city-loc-134 city-loc-76)
  (= (road-length city-loc-134 city-loc-76) 18)
  ; 2012,584 -> 2123,450
  (road city-loc-76 city-loc-134)
  (= (road-length city-loc-76 city-loc-134) 18)
  ; 1737,460 -> 1629,500
  (road city-loc-135 city-loc-63)
  (= (road-length city-loc-135 city-loc-63) 12)
  ; 1629,500 -> 1737,460
  (road city-loc-63 city-loc-135)
  (= (road-length city-loc-63 city-loc-135) 12)
  ; 1737,460 -> 1664,600
  (road city-loc-135 city-loc-70)
  (= (road-length city-loc-135 city-loc-70) 16)
  ; 1664,600 -> 1737,460
  (road city-loc-70 city-loc-135)
  (= (road-length city-loc-70 city-loc-135) 16)
  ; 1737,460 -> 1760,360
  (road city-loc-135 city-loc-90)
  (= (road-length city-loc-135 city-loc-90) 11)
  ; 1760,360 -> 1737,460
  (road city-loc-90 city-loc-135)
  (= (road-length city-loc-90 city-loc-135) 11)
  ; 2677,474 -> 2773,626
  (road city-loc-136 city-loc-86)
  (= (road-length city-loc-136 city-loc-86) 18)
  ; 2773,626 -> 2677,474
  (road city-loc-86 city-loc-136)
  (= (road-length city-loc-86 city-loc-136) 18)
  ; 2677,474 -> 2701,294
  (road city-loc-136 city-loc-108)
  (= (road-length city-loc-136 city-loc-108) 19)
  ; 2701,294 -> 2677,474
  (road city-loc-108 city-loc-136)
  (= (road-length city-loc-108 city-loc-136) 19)
  ; 2677,474 -> 2479,473
  (road city-loc-136 city-loc-119)
  (= (road-length city-loc-136 city-loc-119) 20)
  ; 2479,473 -> 2677,474
  (road city-loc-119 city-loc-136)
  (= (road-length city-loc-119 city-loc-136) 20)
  ; 1614,891 -> 1631,733
  (road city-loc-137 city-loc-58)
  (= (road-length city-loc-137 city-loc-58) 16)
  ; 1631,733 -> 1614,891
  (road city-loc-58 city-loc-137)
  (= (road-length city-loc-58 city-loc-137) 16)
  ; 1614,891 -> 1530,746
  (road city-loc-137 city-loc-60)
  (= (road-length city-loc-137 city-loc-60) 17)
  ; 1530,746 -> 1614,891
  (road city-loc-60 city-loc-137)
  (= (road-length city-loc-60 city-loc-137) 17)
  ; 1614,891 -> 1770,931
  (road city-loc-137 city-loc-75)
  (= (road-length city-loc-137 city-loc-75) 17)
  ; 1770,931 -> 1614,891
  (road city-loc-75 city-loc-137)
  (= (road-length city-loc-75 city-loc-137) 17)
  ; 486,1392 -> 482,1577
  (road city-loc-138 city-loc-13)
  (= (road-length city-loc-138 city-loc-13) 19)
  ; 482,1577 -> 486,1392
  (road city-loc-13 city-loc-138)
  (= (road-length city-loc-13 city-loc-138) 19)
  ; 486,1392 -> 607,1236
  (road city-loc-138 city-loc-39)
  (= (road-length city-loc-138 city-loc-39) 20)
  ; 607,1236 -> 486,1392
  (road city-loc-39 city-loc-138)
  (= (road-length city-loc-39 city-loc-138) 20)
  ; 486,1392 -> 449,1195
  (road city-loc-138 city-loc-121)
  (= (road-length city-loc-138 city-loc-121) 20)
  ; 449,1195 -> 486,1392
  (road city-loc-121 city-loc-138)
  (= (road-length city-loc-121 city-loc-138) 20)
  ; 85,1433 -> 9,1535
  (road city-loc-139 city-loc-16)
  (= (road-length city-loc-139 city-loc-16) 13)
  ; 9,1535 -> 85,1433
  (road city-loc-16 city-loc-139)
  (= (road-length city-loc-16 city-loc-139) 13)
  ; 2130,1798 -> 1970,1805
  (road city-loc-140 city-loc-72)
  (= (road-length city-loc-140 city-loc-72) 16)
  ; 1970,1805 -> 2130,1798
  (road city-loc-72 city-loc-140)
  (= (road-length city-loc-72 city-loc-140) 16)
  ; 2960,1155 -> 3098,1236
  (road city-loc-141 city-loc-103)
  (= (road-length city-loc-141 city-loc-103) 16)
  ; 3098,1236 -> 2960,1155
  (road city-loc-103 city-loc-141)
  (= (road-length city-loc-103 city-loc-141) 16)
  ; 2960,1155 -> 3067,1001
  (road city-loc-141 city-loc-105)
  (= (road-length city-loc-141 city-loc-105) 19)
  ; 3067,1001 -> 2960,1155
  (road city-loc-105 city-loc-141)
  (= (road-length city-loc-105 city-loc-141) 19)
  ; 2514,850 -> 2514,1037
  (road city-loc-143 city-loc-2)
  (= (road-length city-loc-143 city-loc-2) 19)
  ; 2514,1037 -> 2514,850
  (road city-loc-2 city-loc-143)
  (= (road-length city-loc-2 city-loc-143) 19)
  ; 2514,850 -> 2375,844
  (road city-loc-143 city-loc-41)
  (= (road-length city-loc-143 city-loc-41) 14)
  ; 2375,844 -> 2514,850
  (road city-loc-41 city-loc-143)
  (= (road-length city-loc-41 city-loc-143) 14)
  ; 663,691 -> 778,580
  (road city-loc-144 city-loc-19)
  (= (road-length city-loc-144 city-loc-19) 16)
  ; 778,580 -> 663,691
  (road city-loc-19 city-loc-144)
  (= (road-length city-loc-19 city-loc-144) 16)
  ; 896,2393 -> 886,2237
  (road city-loc-146 city-loc-6)
  (= (road-length city-loc-146 city-loc-6) 16)
  ; 886,2237 -> 896,2393
  (road city-loc-6 city-loc-146)
  (= (road-length city-loc-6 city-loc-146) 16)
  ; 896,2393 -> 886,2578
  (road city-loc-146 city-loc-68)
  (= (road-length city-loc-146 city-loc-68) 19)
  ; 886,2578 -> 896,2393
  (road city-loc-68 city-loc-146)
  (= (road-length city-loc-68 city-loc-146) 19)
  ; 143,2751 -> 73,2560
  (road city-loc-147 city-loc-83)
  (= (road-length city-loc-147 city-loc-83) 21)
  ; 73,2560 -> 143,2751
  (road city-loc-83 city-loc-147)
  (= (road-length city-loc-83 city-loc-147) 21)
  ; 143,2751 -> 343,2694
  (road city-loc-147 city-loc-132)
  (= (road-length city-loc-147 city-loc-132) 21)
  ; 343,2694 -> 143,2751
  (road city-loc-132 city-loc-147)
  (= (road-length city-loc-132 city-loc-147) 21)
  ; 3197,2378 -> 3275,2227
  (road city-loc-149 city-loc-109)
  (= (road-length city-loc-149 city-loc-109) 17)
  ; 3275,2227 -> 3197,2378
  (road city-loc-109 city-loc-149)
  (= (road-length city-loc-109 city-loc-149) 17)
  ; 557,240 -> 631,314
  (road city-loc-150 city-loc-29)
  (= (road-length city-loc-150 city-loc-29) 11)
  ; 631,314 -> 557,240
  (road city-loc-29 city-loc-150)
  (= (road-length city-loc-29 city-loc-150) 11)
  ; 557,240 -> 618,65
  (road city-loc-150 city-loc-35)
  (= (road-length city-loc-150 city-loc-35) 19)
  ; 618,65 -> 557,240
  (road city-loc-35 city-loc-150)
  (= (road-length city-loc-35 city-loc-150) 19)
  ; 2489,736 -> 2375,844
  (road city-loc-151 city-loc-41)
  (= (road-length city-loc-151 city-loc-41) 16)
  ; 2375,844 -> 2489,736
  (road city-loc-41 city-loc-151)
  (= (road-length city-loc-41 city-loc-151) 16)
  ; 2489,736 -> 2514,850
  (road city-loc-151 city-loc-143)
  (= (road-length city-loc-151 city-loc-143) 12)
  ; 2514,850 -> 2489,736
  (road city-loc-143 city-loc-151)
  (= (road-length city-loc-143 city-loc-151) 12)
  ; 449,215 -> 631,314
  (road city-loc-152 city-loc-29)
  (= (road-length city-loc-152 city-loc-29) 21)
  ; 631,314 -> 449,215
  (road city-loc-29 city-loc-152)
  (= (road-length city-loc-29 city-loc-152) 21)
  ; 449,215 -> 313,133
  (road city-loc-152 city-loc-101)
  (= (road-length city-loc-152 city-loc-101) 16)
  ; 313,133 -> 449,215
  (road city-loc-101 city-loc-152)
  (= (road-length city-loc-101 city-loc-152) 16)
  ; 449,215 -> 308,308
  (road city-loc-152 city-loc-106)
  (= (road-length city-loc-152 city-loc-106) 17)
  ; 308,308 -> 449,215
  (road city-loc-106 city-loc-152)
  (= (road-length city-loc-106 city-loc-152) 17)
  ; 449,215 -> 557,240
  (road city-loc-152 city-loc-150)
  (= (road-length city-loc-152 city-loc-150) 12)
  ; 557,240 -> 449,215
  (road city-loc-150 city-loc-152)
  (= (road-length city-loc-150 city-loc-152) 12)
  ; 1186,243 -> 1365,216
  (road city-loc-153 city-loc-38)
  (= (road-length city-loc-153 city-loc-38) 19)
  ; 1365,216 -> 1186,243
  (road city-loc-38 city-loc-153)
  (= (road-length city-loc-38 city-loc-153) 19)
  ; 1186,243 -> 1311,324
  (road city-loc-153 city-loc-49)
  (= (road-length city-loc-153 city-loc-49) 15)
  ; 1311,324 -> 1186,243
  (road city-loc-49 city-loc-153)
  (= (road-length city-loc-49 city-loc-153) 15)
  ; 2228,1947 -> 2130,1798
  (road city-loc-155 city-loc-140)
  (= (road-length city-loc-155 city-loc-140) 18)
  ; 2130,1798 -> 2228,1947
  (road city-loc-140 city-loc-155)
  (= (road-length city-loc-140 city-loc-155) 18)
  ; 122,738 -> 285,638
  (road city-loc-156 city-loc-133)
  (= (road-length city-loc-156 city-loc-133) 20)
  ; 285,638 -> 122,738
  (road city-loc-133 city-loc-156)
  (= (road-length city-loc-133 city-loc-156) 20)
  ; 390,1445 -> 482,1577
  (road city-loc-157 city-loc-13)
  (= (road-length city-loc-157 city-loc-13) 17)
  ; 482,1577 -> 390,1445
  (road city-loc-13 city-loc-157)
  (= (road-length city-loc-13 city-loc-157) 17)
  ; 390,1445 -> 326,1592
  (road city-loc-157 city-loc-32)
  (= (road-length city-loc-157 city-loc-32) 16)
  ; 326,1592 -> 390,1445
  (road city-loc-32 city-loc-157)
  (= (road-length city-loc-32 city-loc-157) 16)
  ; 390,1445 -> 486,1392
  (road city-loc-157 city-loc-138)
  (= (road-length city-loc-157 city-loc-138) 11)
  ; 486,1392 -> 390,1445
  (road city-loc-138 city-loc-157)
  (= (road-length city-loc-138 city-loc-157) 11)
  ; 3210,1995 -> 3071,2127
  (road city-loc-158 city-loc-74)
  (= (road-length city-loc-158 city-loc-74) 20)
  ; 3071,2127 -> 3210,1995
  (road city-loc-74 city-loc-158)
  (= (road-length city-loc-74 city-loc-158) 20)
  ; 3210,1995 -> 3024,1911
  (road city-loc-158 city-loc-98)
  (= (road-length city-loc-158 city-loc-98) 21)
  ; 3024,1911 -> 3210,1995
  (road city-loc-98 city-loc-158)
  (= (road-length city-loc-98 city-loc-158) 21)
  ; 1615,2312 -> 1559,2473
  (road city-loc-159 city-loc-100)
  (= (road-length city-loc-159 city-loc-100) 17)
  ; 1559,2473 -> 1615,2312
  (road city-loc-100 city-loc-159)
  (= (road-length city-loc-100 city-loc-159) 17)
  ; 660,2700 -> 636,2827
  (road city-loc-160 city-loc-5)
  (= (road-length city-loc-160 city-loc-5) 13)
  ; 636,2827 -> 660,2700
  (road city-loc-5 city-loc-160)
  (= (road-length city-loc-5 city-loc-160) 13)
  ; 57,2127 -> 142,2276
  (road city-loc-161 city-loc-118)
  (= (road-length city-loc-161 city-loc-118) 18)
  ; 142,2276 -> 57,2127
  (road city-loc-118 city-loc-161)
  (= (road-length city-loc-118 city-loc-161) 18)
  ; 2284,2605 -> 2327,2808
  (road city-loc-162 city-loc-24)
  (= (road-length city-loc-162 city-loc-24) 21)
  ; 2327,2808 -> 2284,2605
  (road city-loc-24 city-loc-162)
  (= (road-length city-loc-24 city-loc-162) 21)
  ; 2284,2605 -> 2362,2697
  (road city-loc-162 city-loc-46)
  (= (road-length city-loc-162 city-loc-46) 13)
  ; 2362,2697 -> 2284,2605
  (road city-loc-46 city-loc-162)
  (= (road-length city-loc-46 city-loc-162) 13)
  ; 2284,2605 -> 2247,2473
  (road city-loc-162 city-loc-129)
  (= (road-length city-loc-162 city-loc-129) 14)
  ; 2247,2473 -> 2284,2605
  (road city-loc-129 city-loc-162)
  (= (road-length city-loc-129 city-loc-162) 14)
  ; 2973,111 -> 3129,69
  (road city-loc-163 city-loc-52)
  (= (road-length city-loc-163 city-loc-52) 17)
  ; 3129,69 -> 2973,111
  (road city-loc-52 city-loc-163)
  (= (road-length city-loc-52 city-loc-163) 17)
  ; 2973,111 -> 2982,256
  (road city-loc-163 city-loc-120)
  (= (road-length city-loc-163 city-loc-120) 15)
  ; 2982,256 -> 2973,111
  (road city-loc-120 city-loc-163)
  (= (road-length city-loc-120 city-loc-163) 15)
  ; 3349,2415 -> 3275,2227
  (road city-loc-164 city-loc-109)
  (= (road-length city-loc-164 city-loc-109) 21)
  ; 3275,2227 -> 3349,2415
  (road city-loc-109 city-loc-164)
  (= (road-length city-loc-109 city-loc-164) 21)
  ; 3349,2415 -> 3197,2378
  (road city-loc-164 city-loc-149)
  (= (road-length city-loc-164 city-loc-149) 16)
  ; 3197,2378 -> 3349,2415
  (road city-loc-149 city-loc-164)
  (= (road-length city-loc-149 city-loc-164) 16)
  ; 2259,684 -> 2375,844
  (road city-loc-165 city-loc-41)
  (= (road-length city-loc-165 city-loc-41) 20)
  ; 2375,844 -> 2259,684
  (road city-loc-41 city-loc-165)
  (= (road-length city-loc-41 city-loc-165) 20)
  ; 2314,2325 -> 2436,2407
  (road city-loc-167 city-loc-10)
  (= (road-length city-loc-167 city-loc-10) 15)
  ; 2436,2407 -> 2314,2325
  (road city-loc-10 city-loc-167)
  (= (road-length city-loc-10 city-loc-167) 15)
  ; 2314,2325 -> 2143,2293
  (road city-loc-167 city-loc-33)
  (= (road-length city-loc-167 city-loc-33) 18)
  ; 2143,2293 -> 2314,2325
  (road city-loc-33 city-loc-167)
  (= (road-length city-loc-33 city-loc-167) 18)
  ; 2314,2325 -> 2247,2473
  (road city-loc-167 city-loc-129)
  (= (road-length city-loc-167 city-loc-129) 17)
  ; 2247,2473 -> 2314,2325
  (road city-loc-129 city-loc-167)
  (= (road-length city-loc-129 city-loc-167) 17)
  ; 2747,2689 -> 2629,2699
  (road city-loc-168 city-loc-28)
  (= (road-length city-loc-168 city-loc-28) 12)
  ; 2629,2699 -> 2747,2689
  (road city-loc-28 city-loc-168)
  (= (road-length city-loc-28 city-loc-168) 12)
  ; 1241,805 -> 1201,647
  (road city-loc-169 city-loc-3)
  (= (road-length city-loc-169 city-loc-3) 17)
  ; 1201,647 -> 1241,805
  (road city-loc-3 city-loc-169)
  (= (road-length city-loc-3 city-loc-169) 17)
  ; 2234,1383 -> 2333,1317
  (road city-loc-170 city-loc-45)
  (= (road-length city-loc-170 city-loc-45) 12)
  ; 2333,1317 -> 2234,1383
  (road city-loc-45 city-loc-170)
  (= (road-length city-loc-45 city-loc-170) 12)
  ; 1506,2046 -> 1391,1927
  (road city-loc-171 city-loc-54)
  (= (road-length city-loc-171 city-loc-54) 17)
  ; 1391,1927 -> 1506,2046
  (road city-loc-54 city-loc-171)
  (= (road-length city-loc-54 city-loc-171) 17)
  ; 2612,1696 -> 2532,1514
  (road city-loc-172 city-loc-26)
  (= (road-length city-loc-172 city-loc-26) 20)
  ; 2532,1514 -> 2612,1696
  (road city-loc-26 city-loc-172)
  (= (road-length city-loc-26 city-loc-172) 20)
  ; 2612,1696 -> 2504,1623
  (road city-loc-172 city-loc-73)
  (= (road-length city-loc-172 city-loc-73) 13)
  ; 2504,1623 -> 2612,1696
  (road city-loc-73 city-loc-172)
  (= (road-length city-loc-73 city-loc-172) 13)
  ; 1491,3016 -> 1447,2880
  (road city-loc-173 city-loc-40)
  (= (road-length city-loc-173 city-loc-40) 15)
  ; 1447,2880 -> 1491,3016
  (road city-loc-40 city-loc-173)
  (= (road-length city-loc-40 city-loc-173) 15)
  ; 1491,3016 -> 1552,2896
  (road city-loc-173 city-loc-78)
  (= (road-length city-loc-173 city-loc-78) 14)
  ; 1552,2896 -> 1491,3016
  (road city-loc-78 city-loc-173)
  (= (road-length city-loc-78 city-loc-173) 14)
  ; 1491,3016 -> 1609,3027
  (road city-loc-173 city-loc-123)
  (= (road-length city-loc-173 city-loc-123) 12)
  ; 1609,3027 -> 1491,3016
  (road city-loc-123 city-loc-173)
  (= (road-length city-loc-123 city-loc-173) 12)
  ; 1161,1157 -> 1231,1249
  (road city-loc-175 city-loc-20)
  (= (road-length city-loc-175 city-loc-20) 12)
  ; 1231,1249 -> 1161,1157
  (road city-loc-20 city-loc-175)
  (= (road-length city-loc-20 city-loc-175) 12)
  ; 1161,1157 -> 1109,1323
  (road city-loc-175 city-loc-107)
  (= (road-length city-loc-175 city-loc-107) 18)
  ; 1109,1323 -> 1161,1157
  (road city-loc-107 city-loc-175)
  (= (road-length city-loc-107 city-loc-175) 18)
  ; 485,2745 -> 636,2827
  (road city-loc-178 city-loc-5)
  (= (road-length city-loc-178 city-loc-5) 18)
  ; 636,2827 -> 485,2745
  (road city-loc-5 city-loc-178)
  (= (road-length city-loc-5 city-loc-178) 18)
  ; 485,2745 -> 416,2605
  (road city-loc-178 city-loc-11)
  (= (road-length city-loc-178 city-loc-11) 16)
  ; 416,2605 -> 485,2745
  (road city-loc-11 city-loc-178)
  (= (road-length city-loc-11 city-loc-178) 16)
  ; 485,2745 -> 343,2694
  (road city-loc-178 city-loc-132)
  (= (road-length city-loc-178 city-loc-132) 16)
  ; 343,2694 -> 485,2745
  (road city-loc-132 city-loc-178)
  (= (road-length city-loc-132 city-loc-178) 16)
  ; 485,2745 -> 660,2700
  (road city-loc-178 city-loc-160)
  (= (road-length city-loc-178 city-loc-160) 19)
  ; 660,2700 -> 485,2745
  (road city-loc-160 city-loc-178)
  (= (road-length city-loc-160 city-loc-178) 19)
  ; 2443,1786 -> 2504,1623
  (road city-loc-181 city-loc-73)
  (= (road-length city-loc-181 city-loc-73) 18)
  ; 2504,1623 -> 2443,1786
  (road city-loc-73 city-loc-181)
  (= (road-length city-loc-73 city-loc-181) 18)
  ; 2443,1786 -> 2500,1878
  (road city-loc-181 city-loc-127)
  (= (road-length city-loc-181 city-loc-127) 11)
  ; 2500,1878 -> 2443,1786
  (road city-loc-127 city-loc-181)
  (= (road-length city-loc-127 city-loc-181) 11)
  ; 2443,1786 -> 2612,1696
  (road city-loc-181 city-loc-172)
  (= (road-length city-loc-181 city-loc-172) 20)
  ; 2612,1696 -> 2443,1786
  (road city-loc-172 city-loc-181)
  (= (road-length city-loc-172 city-loc-181) 20)
  ; 1615,114 -> 1733,223
  (road city-loc-182 city-loc-47)
  (= (road-length city-loc-182 city-loc-47) 17)
  ; 1733,223 -> 1615,114
  (road city-loc-47 city-loc-182)
  (= (road-length city-loc-47 city-loc-182) 17)
  ; 1615,114 -> 1477,32
  (road city-loc-182 city-loc-48)
  (= (road-length city-loc-182 city-loc-48) 17)
  ; 1477,32 -> 1615,114
  (road city-loc-48 city-loc-182)
  (= (road-length city-loc-48 city-loc-182) 17)
  ; 1615,114 -> 1777,72
  (road city-loc-182 city-loc-97)
  (= (road-length city-loc-182 city-loc-97) 17)
  ; 1777,72 -> 1615,114
  (road city-loc-97 city-loc-182)
  (= (road-length city-loc-97 city-loc-182) 17)
  ; 2750,1843 -> 2612,1696
  (road city-loc-183 city-loc-172)
  (= (road-length city-loc-183 city-loc-172) 21)
  ; 2612,1696 -> 2750,1843
  (road city-loc-172 city-loc-183)
  (= (road-length city-loc-172 city-loc-183) 21)
  ; 3307,178 -> 3129,69
  (road city-loc-184 city-loc-52)
  (= (road-length city-loc-184 city-loc-52) 21)
  ; 3129,69 -> 3307,178
  (road city-loc-52 city-loc-184)
  (= (road-length city-loc-52 city-loc-184) 21)
  ; 3307,178 -> 3239,315
  (road city-loc-184 city-loc-85)
  (= (road-length city-loc-184 city-loc-85) 16)
  ; 3239,315 -> 3307,178
  (road city-loc-85 city-loc-184)
  (= (road-length city-loc-85 city-loc-184) 16)
  ; 3315,2977 -> 3200,2861
  (road city-loc-185 city-loc-148)
  (= (road-length city-loc-185 city-loc-148) 17)
  ; 3200,2861 -> 3315,2977
  (road city-loc-148 city-loc-185)
  (= (road-length city-loc-148 city-loc-185) 17)
  ; 2722,2495 -> 2585,2528
  (road city-loc-186 city-loc-57)
  (= (road-length city-loc-186 city-loc-57) 15)
  ; 2585,2528 -> 2722,2495
  (road city-loc-57 city-loc-186)
  (= (road-length city-loc-57 city-loc-186) 15)
  ; 2722,2495 -> 2654,2383
  (road city-loc-186 city-loc-82)
  (= (road-length city-loc-186 city-loc-82) 14)
  ; 2654,2383 -> 2722,2495
  (road city-loc-82 city-loc-186)
  (= (road-length city-loc-82 city-loc-186) 14)
  ; 2722,2495 -> 2747,2689
  (road city-loc-186 city-loc-168)
  (= (road-length city-loc-186 city-loc-168) 20)
  ; 2747,2689 -> 2722,2495
  (road city-loc-168 city-loc-186)
  (= (road-length city-loc-168 city-loc-186) 20)
  ; 2996,1709 -> 2858,1625
  (road city-loc-187 city-loc-69)
  (= (road-length city-loc-187 city-loc-69) 17)
  ; 2858,1625 -> 2996,1709
  (road city-loc-69 city-loc-187)
  (= (road-length city-loc-69 city-loc-187) 17)
  ; 2996,1709 -> 3024,1911
  (road city-loc-187 city-loc-98)
  (= (road-length city-loc-187 city-loc-98) 21)
  ; 3024,1911 -> 2996,1709
  (road city-loc-98 city-loc-187)
  (= (road-length city-loc-98 city-loc-187) 21)
  ; 1955,30 -> 1777,72
  (road city-loc-188 city-loc-97)
  (= (road-length city-loc-188 city-loc-97) 19)
  ; 1777,72 -> 1955,30
  (road city-loc-97 city-loc-188)
  (= (road-length city-loc-97 city-loc-188) 19)
  ; 1749,3189 -> 1664,3263
  (road city-loc-189 city-loc-22)
  (= (road-length city-loc-189 city-loc-22) 12)
  ; 1664,3263 -> 1749,3189
  (road city-loc-22 city-loc-189)
  (= (road-length city-loc-22 city-loc-189) 12)
  ; 2589,1995 -> 2500,1878
  (road city-loc-190 city-loc-127)
  (= (road-length city-loc-190 city-loc-127) 15)
  ; 2500,1878 -> 2589,1995
  (road city-loc-127 city-loc-190)
  (= (road-length city-loc-127 city-loc-190) 15)
  ; 552,718 -> 385,807
  (road city-loc-191 city-loc-64)
  (= (road-length city-loc-191 city-loc-64) 19)
  ; 385,807 -> 552,718
  (road city-loc-64 city-loc-191)
  (= (road-length city-loc-64 city-loc-191) 19)
  ; 552,718 -> 381,674
  (road city-loc-191 city-loc-80)
  (= (road-length city-loc-191 city-loc-80) 18)
  ; 381,674 -> 552,718
  (road city-loc-80 city-loc-191)
  (= (road-length city-loc-80 city-loc-191) 18)
  ; 552,718 -> 663,691
  (road city-loc-191 city-loc-144)
  (= (road-length city-loc-191 city-loc-144) 12)
  ; 663,691 -> 552,718
  (road city-loc-144 city-loc-191)
  (= (road-length city-loc-144 city-loc-191) 12)
  ; 2192,2191 -> 2143,2293
  (road city-loc-192 city-loc-33)
  (= (road-length city-loc-192 city-loc-33) 12)
  ; 2143,2293 -> 2192,2191
  (road city-loc-33 city-loc-192)
  (= (road-length city-loc-33 city-loc-192) 12)
  ; 2192,2191 -> 1983,2190
  (road city-loc-192 city-loc-125)
  (= (road-length city-loc-192 city-loc-125) 21)
  ; 1983,2190 -> 2192,2191
  (road city-loc-125 city-loc-192)
  (= (road-length city-loc-125 city-loc-192) 21)
  ; 2192,2191 -> 2314,2325
  (road city-loc-192 city-loc-167)
  (= (road-length city-loc-192 city-loc-167) 19)
  ; 2314,2325 -> 2192,2191
  (road city-loc-167 city-loc-192)
  (= (road-length city-loc-167 city-loc-192) 19)
  ; 2948,1277 -> 3098,1236
  (road city-loc-193 city-loc-103)
  (= (road-length city-loc-193 city-loc-103) 16)
  ; 3098,1236 -> 2948,1277
  (road city-loc-103 city-loc-193)
  (= (road-length city-loc-103 city-loc-193) 16)
  ; 2948,1277 -> 2960,1155
  (road city-loc-193 city-loc-141)
  (= (road-length city-loc-193 city-loc-141) 13)
  ; 2960,1155 -> 2948,1277
  (road city-loc-141 city-loc-193)
  (= (road-length city-loc-141 city-loc-193) 13)
  ; 3211,1783 -> 3210,1995
  (road city-loc-194 city-loc-158)
  (= (road-length city-loc-194 city-loc-158) 22)
  ; 3210,1995 -> 3211,1783
  (road city-loc-158 city-loc-194)
  (= (road-length city-loc-158 city-loc-194) 22)
  ; 2855,231 -> 2701,294
  (road city-loc-196 city-loc-108)
  (= (road-length city-loc-196 city-loc-108) 17)
  ; 2701,294 -> 2855,231
  (road city-loc-108 city-loc-196)
  (= (road-length city-loc-108 city-loc-196) 17)
  ; 2855,231 -> 2982,256
  (road city-loc-196 city-loc-120)
  (= (road-length city-loc-196 city-loc-120) 13)
  ; 2982,256 -> 2855,231
  (road city-loc-120 city-loc-196)
  (= (road-length city-loc-120 city-loc-196) 13)
  ; 2855,231 -> 2973,111
  (road city-loc-196 city-loc-163)
  (= (road-length city-loc-196 city-loc-163) 17)
  ; 2973,111 -> 2855,231
  (road city-loc-163 city-loc-196)
  (= (road-length city-loc-163 city-loc-196) 17)
  ; 2905,637 -> 2773,626
  (road city-loc-197 city-loc-86)
  (= (road-length city-loc-197 city-loc-86) 14)
  ; 2773,626 -> 2905,637
  (road city-loc-86 city-loc-197)
  (= (road-length city-loc-86 city-loc-197) 14)
  ; 2905,637 -> 2922,757
  (road city-loc-197 city-loc-87)
  (= (road-length city-loc-197 city-loc-87) 13)
  ; 2922,757 -> 2905,637
  (road city-loc-87 city-loc-197)
  (= (road-length city-loc-87 city-loc-197) 13)
  ; 1736,1491 -> 1644,1351
  (road city-loc-198 city-loc-53)
  (= (road-length city-loc-198 city-loc-53) 17)
  ; 1644,1351 -> 1736,1491
  (road city-loc-53 city-loc-198)
  (= (road-length city-loc-53 city-loc-198) 17)
  ; 334,1334 -> 312,1232
  (road city-loc-199 city-loc-81)
  (= (road-length city-loc-199 city-loc-81) 11)
  ; 312,1232 -> 334,1334
  (road city-loc-81 city-loc-199)
  (= (road-length city-loc-81 city-loc-199) 11)
  ; 334,1334 -> 449,1195
  (road city-loc-199 city-loc-121)
  (= (road-length city-loc-199 city-loc-121) 18)
  ; 449,1195 -> 334,1334
  (road city-loc-121 city-loc-199)
  (= (road-length city-loc-121 city-loc-199) 18)
  ; 334,1334 -> 486,1392
  (road city-loc-199 city-loc-138)
  (= (road-length city-loc-199 city-loc-138) 17)
  ; 486,1392 -> 334,1334
  (road city-loc-138 city-loc-199)
  (= (road-length city-loc-138 city-loc-199) 17)
  ; 334,1334 -> 390,1445
  (road city-loc-199 city-loc-157)
  (= (road-length city-loc-199 city-loc-157) 13)
  ; 390,1445 -> 334,1334
  (road city-loc-157 city-loc-199)
  (= (road-length city-loc-157 city-loc-199) 13)
  ; 2780,1331 -> 2743,1172
  (road city-loc-200 city-loc-177)
  (= (road-length city-loc-200 city-loc-177) 17)
  ; 2743,1172 -> 2780,1331
  (road city-loc-177 city-loc-200)
  (= (road-length city-loc-177 city-loc-200) 17)
  ; 2780,1331 -> 2948,1277
  (road city-loc-200 city-loc-193)
  (= (road-length city-loc-200 city-loc-193) 18)
  ; 2948,1277 -> 2780,1331
  (road city-loc-193 city-loc-200)
  (= (road-length city-loc-193 city-loc-200) 18)
  ; 1808,1122 -> 1770,931
  (road city-loc-201 city-loc-75)
  (= (road-length city-loc-201 city-loc-75) 20)
  ; 1770,931 -> 1808,1122
  (road city-loc-75 city-loc-201)
  (= (road-length city-loc-75 city-loc-201) 20)
  ; 1612,1978 -> 1775,2110
  (road city-loc-202 city-loc-12)
  (= (road-length city-loc-202 city-loc-12) 21)
  ; 1775,2110 -> 1612,1978
  (road city-loc-12 city-loc-202)
  (= (road-length city-loc-12 city-loc-202) 21)
  ; 1612,1978 -> 1506,2046
  (road city-loc-202 city-loc-171)
  (= (road-length city-loc-202 city-loc-171) 13)
  ; 1506,2046 -> 1612,1978
  (road city-loc-171 city-loc-202)
  (= (road-length city-loc-171 city-loc-202) 13)
  ; 766,460 -> 778,580
  (road city-loc-203 city-loc-19)
  (= (road-length city-loc-203 city-loc-19) 13)
  ; 778,580 -> 766,460
  (road city-loc-19 city-loc-203)
  (= (road-length city-loc-19 city-loc-203) 13)
  ; 766,460 -> 631,314
  (road city-loc-203 city-loc-29)
  (= (road-length city-loc-203 city-loc-29) 20)
  ; 631,314 -> 766,460
  (road city-loc-29 city-loc-203)
  (= (road-length city-loc-29 city-loc-203) 20)
  ; 2312,104 -> 2144,232
  (road city-loc-204 city-loc-142)
  (= (road-length city-loc-204 city-loc-142) 22)
  ; 2144,232 -> 2312,104
  (road city-loc-142 city-loc-204)
  (= (road-length city-loc-142 city-loc-204) 22)
  ; 1349,688 -> 1201,647
  (road city-loc-205 city-loc-3)
  (= (road-length city-loc-205 city-loc-3) 16)
  ; 1201,647 -> 1349,688
  (road city-loc-3 city-loc-205)
  (= (road-length city-loc-3 city-loc-205) 16)
  ; 1349,688 -> 1318,534
  (road city-loc-205 city-loc-27)
  (= (road-length city-loc-205 city-loc-27) 16)
  ; 1318,534 -> 1349,688
  (road city-loc-27 city-loc-205)
  (= (road-length city-loc-27 city-loc-205) 16)
  ; 1349,688 -> 1423,526
  (road city-loc-205 city-loc-36)
  (= (road-length city-loc-205 city-loc-36) 18)
  ; 1423,526 -> 1349,688
  (road city-loc-36 city-loc-205)
  (= (road-length city-loc-36 city-loc-205) 18)
  ; 1349,688 -> 1530,746
  (road city-loc-205 city-loc-60)
  (= (road-length city-loc-205 city-loc-60) 19)
  ; 1530,746 -> 1349,688
  (road city-loc-60 city-loc-205)
  (= (road-length city-loc-60 city-loc-205) 19)
  ; 1349,688 -> 1241,805
  (road city-loc-205 city-loc-169)
  (= (road-length city-loc-205 city-loc-169) 16)
  ; 1241,805 -> 1349,688
  (road city-loc-169 city-loc-205)
  (= (road-length city-loc-169 city-loc-205) 16)
  ; 1880,2225 -> 1775,2110
  (road city-loc-206 city-loc-12)
  (= (road-length city-loc-206 city-loc-12) 16)
  ; 1775,2110 -> 1880,2225
  (road city-loc-12 city-loc-206)
  (= (road-length city-loc-12 city-loc-206) 16)
  ; 1880,2225 -> 1912,2348
  (road city-loc-206 city-loc-44)
  (= (road-length city-loc-206 city-loc-44) 13)
  ; 1912,2348 -> 1880,2225
  (road city-loc-44 city-loc-206)
  (= (road-length city-loc-44 city-loc-206) 13)
  ; 1880,2225 -> 1853,2045
  (road city-loc-206 city-loc-67)
  (= (road-length city-loc-206 city-loc-67) 19)
  ; 1853,2045 -> 1880,2225
  (road city-loc-67 city-loc-206)
  (= (road-length city-loc-67 city-loc-206) 19)
  ; 1880,2225 -> 1983,2190
  (road city-loc-206 city-loc-125)
  (= (road-length city-loc-206 city-loc-125) 11)
  ; 1983,2190 -> 1880,2225
  (road city-loc-125 city-loc-206)
  (= (road-length city-loc-125 city-loc-206) 11)
  ; 1363,973 -> 1241,805
  (road city-loc-207 city-loc-169)
  (= (road-length city-loc-207 city-loc-169) 21)
  ; 1241,805 -> 1363,973
  (road city-loc-169 city-loc-207)
  (= (road-length city-loc-169 city-loc-207) 21)
  ; 1896,1569 -> 2012,1451
  (road city-loc-208 city-loc-93)
  (= (road-length city-loc-208 city-loc-93) 17)
  ; 2012,1451 -> 1896,1569
  (road city-loc-93 city-loc-208)
  (= (road-length city-loc-93 city-loc-208) 17)
  ; 1896,1569 -> 1736,1491
  (road city-loc-208 city-loc-198)
  (= (road-length city-loc-208 city-loc-198) 18)
  ; 1736,1491 -> 1896,1569
  (road city-loc-198 city-loc-208)
  (= (road-length city-loc-198 city-loc-208) 18)
  ; 422,964 -> 555,1032
  (road city-loc-209 city-loc-34)
  (= (road-length city-loc-209 city-loc-34) 15)
  ; 555,1032 -> 422,964
  (road city-loc-34 city-loc-209)
  (= (road-length city-loc-34 city-loc-209) 15)
  ; 422,964 -> 385,807
  (road city-loc-209 city-loc-64)
  (= (road-length city-loc-209 city-loc-64) 17)
  ; 385,807 -> 422,964
  (road city-loc-64 city-loc-209)
  (= (road-length city-loc-64 city-loc-209) 17)
  ; 422,964 -> 339,1064
  (road city-loc-209 city-loc-112)
  (= (road-length city-loc-209 city-loc-112) 13)
  ; 339,1064 -> 422,964
  (road city-loc-112 city-loc-209)
  (= (road-length city-loc-112 city-loc-209) 13)
  ; 483,2937 -> 636,2827
  (road city-loc-210 city-loc-5)
  (= (road-length city-loc-210 city-loc-5) 19)
  ; 636,2827 -> 483,2937
  (road city-loc-5 city-loc-210)
  (= (road-length city-loc-5 city-loc-210) 19)
  ; 483,2937 -> 683,2926
  (road city-loc-210 city-loc-31)
  (= (road-length city-loc-210 city-loc-31) 20)
  ; 683,2926 -> 483,2937
  (road city-loc-31 city-loc-210)
  (= (road-length city-loc-31 city-loc-210) 20)
  ; 483,2937 -> 485,2745
  (road city-loc-210 city-loc-178)
  (= (road-length city-loc-210 city-loc-178) 20)
  ; 485,2745 -> 483,2937
  (road city-loc-178 city-loc-210)
  (= (road-length city-loc-178 city-loc-210) 20)
  ; 604,1937 -> 684,1777
  (road city-loc-211 city-loc-166)
  (= (road-length city-loc-211 city-loc-166) 18)
  ; 684,1777 -> 604,1937
  (road city-loc-166 city-loc-211)
  (= (road-length city-loc-166 city-loc-211) 18)
  ; 41,2011 -> 57,2127
  (road city-loc-212 city-loc-161)
  (= (road-length city-loc-212 city-loc-161) 12)
  ; 57,2127 -> 41,2011
  (road city-loc-161 city-loc-212)
  (= (road-length city-loc-161 city-loc-212) 12)
  ; 967,1324 -> 994,1524
  (road city-loc-213 city-loc-84)
  (= (road-length city-loc-213 city-loc-84) 21)
  ; 994,1524 -> 967,1324
  (road city-loc-84 city-loc-213)
  (= (road-length city-loc-84 city-loc-213) 21)
  ; 967,1324 -> 1103,1447
  (road city-loc-213 city-loc-96)
  (= (road-length city-loc-213 city-loc-96) 19)
  ; 1103,1447 -> 967,1324
  (road city-loc-96 city-loc-213)
  (= (road-length city-loc-96 city-loc-213) 19)
  ; 967,1324 -> 1109,1323
  (road city-loc-213 city-loc-107)
  (= (road-length city-loc-213 city-loc-107) 15)
  ; 1109,1323 -> 967,1324
  (road city-loc-107 city-loc-213)
  (= (road-length city-loc-107 city-loc-213) 15)
  ; 967,1324 -> 818,1400
  (road city-loc-213 city-loc-154)
  (= (road-length city-loc-213 city-loc-154) 17)
  ; 818,1400 -> 967,1324
  (road city-loc-154 city-loc-213)
  (= (road-length city-loc-154 city-loc-213) 17)
  ; 2303,3245 -> 2319,3044
  (road city-loc-214 city-loc-117)
  (= (road-length city-loc-214 city-loc-117) 21)
  ; 2319,3044 -> 2303,3245
  (road city-loc-117 city-loc-214)
  (= (road-length city-loc-117 city-loc-214) 21)
  ; 1098,2454 -> 896,2393
  (road city-loc-215 city-loc-146)
  (= (road-length city-loc-215 city-loc-146) 22)
  ; 896,2393 -> 1098,2454
  (road city-loc-146 city-loc-215)
  (= (road-length city-loc-146 city-loc-215) 22)
  ; 2565,3363 -> 2708,3213
  (road city-loc-216 city-loc-43)
  (= (road-length city-loc-216 city-loc-43) 21)
  ; 2708,3213 -> 2565,3363
  (road city-loc-43 city-loc-216)
  (= (road-length city-loc-43 city-loc-216) 21)
  ; 2565,3363 -> 2584,3219
  (road city-loc-216 city-loc-116)
  (= (road-length city-loc-216 city-loc-116) 15)
  ; 2584,3219 -> 2565,3363
  (road city-loc-116 city-loc-216)
  (= (road-length city-loc-116 city-loc-216) 15)
  ; 2859,1208 -> 2960,1155
  (road city-loc-217 city-loc-141)
  (= (road-length city-loc-217 city-loc-141) 12)
  ; 2960,1155 -> 2859,1208
  (road city-loc-141 city-loc-217)
  (= (road-length city-loc-141 city-loc-217) 12)
  ; 2859,1208 -> 2743,1172
  (road city-loc-217 city-loc-177)
  (= (road-length city-loc-217 city-loc-177) 13)
  ; 2743,1172 -> 2859,1208
  (road city-loc-177 city-loc-217)
  (= (road-length city-loc-177 city-loc-217) 13)
  ; 2859,1208 -> 2948,1277
  (road city-loc-217 city-loc-193)
  (= (road-length city-loc-217 city-loc-193) 12)
  ; 2948,1277 -> 2859,1208
  (road city-loc-193 city-loc-217)
  (= (road-length city-loc-193 city-loc-217) 12)
  ; 2859,1208 -> 2780,1331
  (road city-loc-217 city-loc-200)
  (= (road-length city-loc-217 city-loc-200) 15)
  ; 2780,1331 -> 2859,1208
  (road city-loc-200 city-loc-217)
  (= (road-length city-loc-200 city-loc-217) 15)
  ; 2279,433 -> 2479,473
  (road city-loc-218 city-loc-119)
  (= (road-length city-loc-218 city-loc-119) 21)
  ; 2479,473 -> 2279,433
  (road city-loc-119 city-loc-218)
  (= (road-length city-loc-119 city-loc-218) 21)
  ; 2279,433 -> 2123,450
  (road city-loc-218 city-loc-134)
  (= (road-length city-loc-218 city-loc-134) 16)
  ; 2123,450 -> 2279,433
  (road city-loc-134 city-loc-218)
  (= (road-length city-loc-134 city-loc-218) 16)
  ; 1247,75 -> 1107,33
  (road city-loc-220 city-loc-4)
  (= (road-length city-loc-220 city-loc-4) 15)
  ; 1107,33 -> 1247,75
  (road city-loc-4 city-loc-220)
  (= (road-length city-loc-4 city-loc-220) 15)
  ; 1247,75 -> 1365,216
  (road city-loc-220 city-loc-38)
  (= (road-length city-loc-220 city-loc-38) 19)
  ; 1365,216 -> 1247,75
  (road city-loc-38 city-loc-220)
  (= (road-length city-loc-38 city-loc-220) 19)
  ; 1247,75 -> 1186,243
  (road city-loc-220 city-loc-153)
  (= (road-length city-loc-220 city-loc-153) 18)
  ; 1186,243 -> 1247,75
  (road city-loc-153 city-loc-220)
  (= (road-length city-loc-153 city-loc-220) 18)
  ; 741,1691 -> 684,1777
  (road city-loc-222 city-loc-166)
  (= (road-length city-loc-222 city-loc-166) 11)
  ; 684,1777 -> 741,1691
  (road city-loc-166 city-loc-222)
  (= (road-length city-loc-166 city-loc-222) 11)
  ; 2187,2067 -> 2228,1947
  (road city-loc-223 city-loc-155)
  (= (road-length city-loc-223 city-loc-155) 13)
  ; 2228,1947 -> 2187,2067
  (road city-loc-155 city-loc-223)
  (= (road-length city-loc-155 city-loc-223) 13)
  ; 2187,2067 -> 2192,2191
  (road city-loc-223 city-loc-192)
  (= (road-length city-loc-223 city-loc-192) 13)
  ; 2192,2191 -> 2187,2067
  (road city-loc-192 city-loc-223)
  (= (road-length city-loc-192 city-loc-223) 13)
  ; 2157,3027 -> 2319,3044
  (road city-loc-224 city-loc-117)
  (= (road-length city-loc-224 city-loc-117) 17)
  ; 2319,3044 -> 2157,3027
  (road city-loc-117 city-loc-224)
  (= (road-length city-loc-117 city-loc-224) 17)
  ; 1151,2986 -> 1212,3073
  (road city-loc-225 city-loc-131)
  (= (road-length city-loc-225 city-loc-131) 11)
  ; 1212,3073 -> 1151,2986
  (road city-loc-131 city-loc-225)
  (= (road-length city-loc-131 city-loc-225) 11)
  ; 265,3364 -> 156,3284
  (road city-loc-226 city-loc-15)
  (= (road-length city-loc-226 city-loc-15) 14)
  ; 156,3284 -> 265,3364
  (road city-loc-15 city-loc-226)
  (= (road-length city-loc-15 city-loc-226) 14)
  ; 265,3364 -> 366,3195
  (road city-loc-226 city-loc-23)
  (= (road-length city-loc-226 city-loc-23) 20)
  ; 366,3195 -> 265,3364
  (road city-loc-23 city-loc-226)
  (= (road-length city-loc-23 city-loc-226) 20)
  ; 1367,1503 -> 1187,1546
  (road city-loc-227 city-loc-92)
  (= (road-length city-loc-227 city-loc-92) 19)
  ; 1187,1546 -> 1367,1503
  (road city-loc-92 city-loc-227)
  (= (road-length city-loc-92 city-loc-227) 19)
  ; 2060,73 -> 2144,232
  (road city-loc-228 city-loc-142)
  (= (road-length city-loc-228 city-loc-142) 18)
  ; 2144,232 -> 2060,73
  (road city-loc-142 city-loc-228)
  (= (road-length city-loc-142 city-loc-228) 18)
  ; 2060,73 -> 1955,30
  (road city-loc-228 city-loc-188)
  (= (road-length city-loc-228 city-loc-188) 12)
  ; 1955,30 -> 2060,73
  (road city-loc-188 city-loc-228)
  (= (road-length city-loc-188 city-loc-228) 12)
  ; 396,2107 -> 491,2138
  (road city-loc-229 city-loc-145)
  (= (road-length city-loc-229 city-loc-145) 10)
  ; 491,2138 -> 396,2107
  (road city-loc-145 city-loc-229)
  (= (road-length city-loc-145 city-loc-229) 10)
  ; 396,2107 -> 281,2069
  (road city-loc-229 city-loc-180)
  (= (road-length city-loc-229 city-loc-180) 13)
  ; 281,2069 -> 396,2107
  (road city-loc-180 city-loc-229)
  (= (road-length city-loc-180 city-loc-229) 13)
  ; 724,113 -> 618,65
  (road city-loc-230 city-loc-35)
  (= (road-length city-loc-230 city-loc-35) 12)
  ; 618,65 -> 724,113
  (road city-loc-35 city-loc-230)
  (= (road-length city-loc-35 city-loc-230) 12)
  ; 724,113 -> 557,240
  (road city-loc-230 city-loc-150)
  (= (road-length city-loc-230 city-loc-150) 21)
  ; 557,240 -> 724,113
  (road city-loc-150 city-loc-230)
  (= (road-length city-loc-150 city-loc-230) 21)
  ; 739,2514 -> 581,2496
  (road city-loc-232 city-loc-21)
  (= (road-length city-loc-232 city-loc-21) 16)
  ; 581,2496 -> 739,2514
  (road city-loc-21 city-loc-232)
  (= (road-length city-loc-21 city-loc-232) 16)
  ; 739,2514 -> 886,2578
  (road city-loc-232 city-loc-68)
  (= (road-length city-loc-232 city-loc-68) 16)
  ; 886,2578 -> 739,2514
  (road city-loc-68 city-loc-232)
  (= (road-length city-loc-68 city-loc-232) 16)
  ; 739,2514 -> 896,2393
  (road city-loc-232 city-loc-146)
  (= (road-length city-loc-232 city-loc-146) 20)
  ; 896,2393 -> 739,2514
  (road city-loc-146 city-loc-232)
  (= (road-length city-loc-146 city-loc-232) 20)
  ; 739,2514 -> 660,2700
  (road city-loc-232 city-loc-160)
  (= (road-length city-loc-232 city-loc-160) 21)
  ; 660,2700 -> 739,2514
  (road city-loc-160 city-loc-232)
  (= (road-length city-loc-160 city-loc-232) 21)
  ; 2956,2145 -> 2840,2250
  (road city-loc-233 city-loc-1)
  (= (road-length city-loc-233 city-loc-1) 16)
  ; 2840,2250 -> 2956,2145
  (road city-loc-1 city-loc-233)
  (= (road-length city-loc-1 city-loc-233) 16)
  ; 2956,2145 -> 2843,2060
  (road city-loc-233 city-loc-25)
  (= (road-length city-loc-233 city-loc-25) 15)
  ; 2843,2060 -> 2956,2145
  (road city-loc-25 city-loc-233)
  (= (road-length city-loc-25 city-loc-233) 15)
  ; 2956,2145 -> 2950,2307
  (road city-loc-233 city-loc-51)
  (= (road-length city-loc-233 city-loc-51) 17)
  ; 2950,2307 -> 2956,2145
  (road city-loc-51 city-loc-233)
  (= (road-length city-loc-51 city-loc-233) 17)
  ; 2956,2145 -> 3071,2127
  (road city-loc-233 city-loc-74)
  (= (road-length city-loc-233 city-loc-74) 12)
  ; 3071,2127 -> 2956,2145
  (road city-loc-74 city-loc-233)
  (= (road-length city-loc-74 city-loc-233) 12)
  ; 2698,2159 -> 2840,2250
  (road city-loc-235 city-loc-1)
  (= (road-length city-loc-235 city-loc-1) 17)
  ; 2840,2250 -> 2698,2159
  (road city-loc-1 city-loc-235)
  (= (road-length city-loc-1 city-loc-235) 17)
  ; 2698,2159 -> 2843,2060
  (road city-loc-235 city-loc-25)
  (= (road-length city-loc-235 city-loc-25) 18)
  ; 2843,2060 -> 2698,2159
  (road city-loc-25 city-loc-235)
  (= (road-length city-loc-25 city-loc-235) 18)
  ; 2698,2159 -> 2728,2273
  (road city-loc-235 city-loc-115)
  (= (road-length city-loc-235 city-loc-115) 12)
  ; 2728,2273 -> 2698,2159
  (road city-loc-115 city-loc-235)
  (= (road-length city-loc-115 city-loc-235) 12)
  ; 2698,2159 -> 2589,1995
  (road city-loc-235 city-loc-190)
  (= (road-length city-loc-235 city-loc-190) 20)
  ; 2589,1995 -> 2698,2159
  (road city-loc-190 city-loc-235)
  (= (road-length city-loc-190 city-loc-235) 20)
  ; 1270,2538 -> 1350,2421
  (road city-loc-236 city-loc-176)
  (= (road-length city-loc-236 city-loc-176) 15)
  ; 1350,2421 -> 1270,2538
  (road city-loc-176 city-loc-236)
  (= (road-length city-loc-176 city-loc-236) 15)
  ; 1270,2538 -> 1098,2454
  (road city-loc-236 city-loc-215)
  (= (road-length city-loc-236 city-loc-215) 20)
  ; 1098,2454 -> 1270,2538
  (road city-loc-215 city-loc-236)
  (= (road-length city-loc-215 city-loc-236) 20)
  ; 3279,1631 -> 3110,1509
  (road city-loc-237 city-loc-79)
  (= (road-length city-loc-237 city-loc-79) 21)
  ; 3110,1509 -> 3279,1631
  (road city-loc-79 city-loc-237)
  (= (road-length city-loc-79 city-loc-237) 21)
  ; 3279,1631 -> 3211,1783
  (road city-loc-237 city-loc-194)
  (= (road-length city-loc-237 city-loc-194) 17)
  ; 3211,1783 -> 3279,1631
  (road city-loc-194 city-loc-237)
  (= (road-length city-loc-194 city-loc-237) 17)
  ; 3054,2383 -> 2950,2307
  (road city-loc-240 city-loc-51)
  (= (road-length city-loc-240 city-loc-51) 13)
  ; 2950,2307 -> 3054,2383
  (road city-loc-51 city-loc-240)
  (= (road-length city-loc-51 city-loc-240) 13)
  ; 3054,2383 -> 3197,2378
  (road city-loc-240 city-loc-149)
  (= (road-length city-loc-240 city-loc-149) 15)
  ; 3197,2378 -> 3054,2383
  (road city-loc-149 city-loc-240)
  (= (road-length city-loc-149 city-loc-240) 15)
  ; 2591,592 -> 2773,626
  (road city-loc-241 city-loc-86)
  (= (road-length city-loc-241 city-loc-86) 19)
  ; 2773,626 -> 2591,592
  (road city-loc-86 city-loc-241)
  (= (road-length city-loc-86 city-loc-241) 19)
  ; 2591,592 -> 2479,473
  (road city-loc-241 city-loc-119)
  (= (road-length city-loc-241 city-loc-119) 17)
  ; 2479,473 -> 2591,592
  (road city-loc-119 city-loc-241)
  (= (road-length city-loc-119 city-loc-241) 17)
  ; 2591,592 -> 2677,474
  (road city-loc-241 city-loc-136)
  (= (road-length city-loc-241 city-loc-136) 15)
  ; 2677,474 -> 2591,592
  (road city-loc-136 city-loc-241)
  (= (road-length city-loc-136 city-loc-241) 15)
  ; 2591,592 -> 2489,736
  (road city-loc-241 city-loc-151)
  (= (road-length city-loc-241 city-loc-151) 18)
  ; 2489,736 -> 2591,592
  (road city-loc-151 city-loc-241)
  (= (road-length city-loc-151 city-loc-241) 18)
  ; 840,38 -> 724,113
  (road city-loc-242 city-loc-230)
  (= (road-length city-loc-242 city-loc-230) 14)
  ; 724,113 -> 840,38
  (road city-loc-230 city-loc-242)
  (= (road-length city-loc-230 city-loc-242) 14)
  ; 566,3347 -> 486,3166
  (road city-loc-243 city-loc-8)
  (= (road-length city-loc-243 city-loc-8) 20)
  ; 486,3166 -> 566,3347
  (road city-loc-8 city-loc-243)
  (= (road-length city-loc-8 city-loc-243) 20)
  ; 1070,2014 -> 1237,1902
  (road city-loc-244 city-loc-30)
  (= (road-length city-loc-244 city-loc-30) 21)
  ; 1237,1902 -> 1070,2014
  (road city-loc-30 city-loc-244)
  (= (road-length city-loc-30 city-loc-244) 21)
  ; 1070,2014 -> 1094,1825
  (road city-loc-244 city-loc-89)
  (= (road-length city-loc-244 city-loc-89) 20)
  ; 1094,1825 -> 1070,2014
  (road city-loc-89 city-loc-244)
  (= (road-length city-loc-89 city-loc-244) 20)
  ; 1070,2014 -> 945,1978
  (road city-loc-244 city-loc-221)
  (= (road-length city-loc-244 city-loc-221) 13)
  ; 945,1978 -> 1070,2014
  (road city-loc-221 city-loc-244)
  (= (road-length city-loc-221 city-loc-244) 13)
  ; 2175,2580 -> 2247,2473
  (road city-loc-245 city-loc-129)
  (= (road-length city-loc-245 city-loc-129) 13)
  ; 2247,2473 -> 2175,2580
  (road city-loc-129 city-loc-245)
  (= (road-length city-loc-129 city-loc-245) 13)
  ; 2175,2580 -> 2284,2605
  (road city-loc-245 city-loc-162)
  (= (road-length city-loc-245 city-loc-162) 12)
  ; 2284,2605 -> 2175,2580
  (road city-loc-162 city-loc-245)
  (= (road-length city-loc-162 city-loc-245) 12)
  ; 152,1312 -> 312,1232
  (road city-loc-246 city-loc-81)
  (= (road-length city-loc-246 city-loc-81) 18)
  ; 312,1232 -> 152,1312
  (road city-loc-81 city-loc-246)
  (= (road-length city-loc-81 city-loc-246) 18)
  ; 152,1312 -> 251,1137
  (road city-loc-246 city-loc-113)
  (= (road-length city-loc-246 city-loc-113) 21)
  ; 251,1137 -> 152,1312
  (road city-loc-113 city-loc-246)
  (= (road-length city-loc-113 city-loc-246) 21)
  ; 152,1312 -> 85,1433
  (road city-loc-246 city-loc-139)
  (= (road-length city-loc-246 city-loc-139) 14)
  ; 85,1433 -> 152,1312
  (road city-loc-139 city-loc-246)
  (= (road-length city-loc-139 city-loc-246) 14)
  ; 152,1312 -> 334,1334
  (road city-loc-246 city-loc-199)
  (= (road-length city-loc-246 city-loc-199) 19)
  ; 334,1334 -> 152,1312
  (road city-loc-199 city-loc-246)
  (= (road-length city-loc-199 city-loc-246) 19)
  ; 1736,2883 -> 1552,2896
  (road city-loc-247 city-loc-78)
  (= (road-length city-loc-247 city-loc-78) 19)
  ; 1552,2896 -> 1736,2883
  (road city-loc-78 city-loc-247)
  (= (road-length city-loc-78 city-loc-247) 19)
  ; 1736,2883 -> 1699,2759
  (road city-loc-247 city-loc-88)
  (= (road-length city-loc-247 city-loc-88) 13)
  ; 1699,2759 -> 1736,2883
  (road city-loc-88 city-loc-247)
  (= (road-length city-loc-88 city-loc-247) 13)
  ; 1736,2883 -> 1609,3027
  (road city-loc-247 city-loc-123)
  (= (road-length city-loc-247 city-loc-123) 20)
  ; 1609,3027 -> 1736,2883
  (road city-loc-123 city-loc-247)
  (= (road-length city-loc-123 city-loc-247) 20)
  ; 2582,295 -> 2701,294
  (road city-loc-248 city-loc-108)
  (= (road-length city-loc-248 city-loc-108) 12)
  ; 2701,294 -> 2582,295
  (road city-loc-108 city-loc-248)
  (= (road-length city-loc-108 city-loc-248) 12)
  ; 2582,295 -> 2479,473
  (road city-loc-248 city-loc-119)
  (= (road-length city-loc-248 city-loc-119) 21)
  ; 2479,473 -> 2582,295
  (road city-loc-119 city-loc-248)
  (= (road-length city-loc-119 city-loc-248) 21)
  ; 2582,295 -> 2677,474
  (road city-loc-248 city-loc-136)
  (= (road-length city-loc-248 city-loc-136) 21)
  ; 2677,474 -> 2582,295
  (road city-loc-136 city-loc-248)
  (= (road-length city-loc-136 city-loc-248) 21)
  ; 1758,785 -> 1631,733
  (road city-loc-249 city-loc-58)
  (= (road-length city-loc-249 city-loc-58) 14)
  ; 1631,733 -> 1758,785
  (road city-loc-58 city-loc-249)
  (= (road-length city-loc-58 city-loc-249) 14)
  ; 1758,785 -> 1664,600
  (road city-loc-249 city-loc-70)
  (= (road-length city-loc-249 city-loc-70) 21)
  ; 1664,600 -> 1758,785
  (road city-loc-70 city-loc-249)
  (= (road-length city-loc-70 city-loc-249) 21)
  ; 1758,785 -> 1770,931
  (road city-loc-249 city-loc-75)
  (= (road-length city-loc-249 city-loc-75) 15)
  ; 1770,931 -> 1758,785
  (road city-loc-75 city-loc-249)
  (= (road-length city-loc-75 city-loc-249) 15)
  ; 1758,785 -> 1847,665
  (road city-loc-249 city-loc-124)
  (= (road-length city-loc-249 city-loc-124) 15)
  ; 1847,665 -> 1758,785
  (road city-loc-124 city-loc-249)
  (= (road-length city-loc-124 city-loc-249) 15)
  ; 1758,785 -> 1614,891
  (road city-loc-249 city-loc-137)
  (= (road-length city-loc-249 city-loc-137) 18)
  ; 1614,891 -> 1758,785
  (road city-loc-137 city-loc-249)
  (= (road-length city-loc-137 city-loc-249) 18)
  ; 218,1001 -> 339,1064
  (road city-loc-250 city-loc-112)
  (= (road-length city-loc-250 city-loc-112) 14)
  ; 339,1064 -> 218,1001
  (road city-loc-112 city-loc-250)
  (= (road-length city-loc-112 city-loc-250) 14)
  ; 218,1001 -> 251,1137
  (road city-loc-250 city-loc-113)
  (= (road-length city-loc-250 city-loc-113) 14)
  ; 251,1137 -> 218,1001
  (road city-loc-113 city-loc-250)
  (= (road-length city-loc-113 city-loc-250) 14)
  ; 218,1001 -> 422,964
  (road city-loc-250 city-loc-209)
  (= (road-length city-loc-250 city-loc-209) 21)
  ; 422,964 -> 218,1001
  (road city-loc-209 city-loc-250)
  (= (road-length city-loc-209 city-loc-250) 21)
  ; 365,2492 -> 416,2605
  (road city-loc-251 city-loc-11)
  (= (road-length city-loc-251 city-loc-11) 13)
  ; 416,2605 -> 365,2492
  (road city-loc-11 city-loc-251)
  (= (road-length city-loc-11 city-loc-251) 13)
  ; 365,2492 -> 343,2694
  (road city-loc-251 city-loc-132)
  (= (road-length city-loc-251 city-loc-132) 21)
  ; 343,2694 -> 365,2492
  (road city-loc-132 city-loc-251)
  (= (road-length city-loc-132 city-loc-251) 21)
  ; 3218,2118 -> 3071,2127
  (road city-loc-252 city-loc-74)
  (= (road-length city-loc-252 city-loc-74) 15)
  ; 3071,2127 -> 3218,2118
  (road city-loc-74 city-loc-252)
  (= (road-length city-loc-74 city-loc-252) 15)
  ; 3218,2118 -> 3275,2227
  (road city-loc-252 city-loc-109)
  (= (road-length city-loc-252 city-loc-109) 13)
  ; 3275,2227 -> 3218,2118
  (road city-loc-109 city-loc-252)
  (= (road-length city-loc-109 city-loc-252) 13)
  ; 3218,2118 -> 3210,1995
  (road city-loc-252 city-loc-158)
  (= (road-length city-loc-252 city-loc-158) 13)
  ; 3210,1995 -> 3218,2118
  (road city-loc-158 city-loc-252)
  (= (road-length city-loc-158 city-loc-252) 13)
  ; 1712,2198 -> 1775,2110
  (road city-loc-253 city-loc-12)
  (= (road-length city-loc-253 city-loc-12) 11)
  ; 1775,2110 -> 1712,2198
  (road city-loc-12 city-loc-253)
  (= (road-length city-loc-12 city-loc-253) 11)
  ; 1712,2198 -> 1853,2045
  (road city-loc-253 city-loc-67)
  (= (road-length city-loc-253 city-loc-67) 21)
  ; 1853,2045 -> 1712,2198
  (road city-loc-67 city-loc-253)
  (= (road-length city-loc-67 city-loc-253) 21)
  ; 1712,2198 -> 1615,2312
  (road city-loc-253 city-loc-159)
  (= (road-length city-loc-253 city-loc-159) 15)
  ; 1615,2312 -> 1712,2198
  (road city-loc-159 city-loc-253)
  (= (road-length city-loc-159 city-loc-253) 15)
  ; 1712,2198 -> 1880,2225
  (road city-loc-253 city-loc-206)
  (= (road-length city-loc-253 city-loc-206) 17)
  ; 1880,2225 -> 1712,2198
  (road city-loc-206 city-loc-253)
  (= (road-length city-loc-206 city-loc-253) 17)
  ; 2729,3334 -> 2708,3213
  (road city-loc-254 city-loc-43)
  (= (road-length city-loc-254 city-loc-43) 13)
  ; 2708,3213 -> 2729,3334
  (road city-loc-43 city-loc-254)
  (= (road-length city-loc-43 city-loc-254) 13)
  ; 2729,3334 -> 2584,3219
  (road city-loc-254 city-loc-116)
  (= (road-length city-loc-254 city-loc-116) 19)
  ; 2584,3219 -> 2729,3334
  (road city-loc-116 city-loc-254)
  (= (road-length city-loc-116 city-loc-254) 19)
  ; 2729,3334 -> 2924,3365
  (road city-loc-254 city-loc-122)
  (= (road-length city-loc-254 city-loc-122) 20)
  ; 2924,3365 -> 2729,3334
  (road city-loc-122 city-loc-254)
  (= (road-length city-loc-122 city-loc-254) 20)
  ; 2729,3334 -> 2565,3363
  (road city-loc-254 city-loc-216)
  (= (road-length city-loc-254 city-loc-216) 17)
  ; 2565,3363 -> 2729,3334
  (road city-loc-216 city-loc-254)
  (= (road-length city-loc-216 city-loc-254) 17)
  ; 3317,872 -> 3225,720
  (road city-loc-255 city-loc-104)
  (= (road-length city-loc-255 city-loc-104) 18)
  ; 3225,720 -> 3317,872
  (road city-loc-104 city-loc-255)
  (= (road-length city-loc-104 city-loc-255) 18)
  ; 3317,872 -> 3350,1029
  (road city-loc-255 city-loc-179)
  (= (road-length city-loc-255 city-loc-179) 16)
  ; 3350,1029 -> 3317,872
  (road city-loc-179 city-loc-255)
  (= (road-length city-loc-179 city-loc-255) 16)
  ; 2946,1011 -> 3067,1001
  (road city-loc-256 city-loc-105)
  (= (road-length city-loc-256 city-loc-105) 13)
  ; 3067,1001 -> 2946,1011
  (road city-loc-105 city-loc-256)
  (= (road-length city-loc-105 city-loc-256) 13)
  ; 2946,1011 -> 2960,1155
  (road city-loc-256 city-loc-141)
  (= (road-length city-loc-256 city-loc-141) 15)
  ; 2960,1155 -> 2946,1011
  (road city-loc-141 city-loc-256)
  (= (road-length city-loc-141 city-loc-256) 15)
  ; 761,3265 -> 857,3093
  (road city-loc-257 city-loc-37)
  (= (road-length city-loc-257 city-loc-37) 20)
  ; 857,3093 -> 761,3265
  (road city-loc-37 city-loc-257)
  (= (road-length city-loc-37 city-loc-257) 20)
  ; 761,3265 -> 885,3252
  (road city-loc-257 city-loc-42)
  (= (road-length city-loc-257 city-loc-42) 13)
  ; 885,3252 -> 761,3265
  (road city-loc-42 city-loc-257)
  (= (road-length city-loc-42 city-loc-257) 13)
  ; 761,3265 -> 566,3347
  (road city-loc-257 city-loc-243)
  (= (road-length city-loc-257 city-loc-243) 22)
  ; 566,3347 -> 761,3265
  (road city-loc-243 city-loc-257)
  (= (road-length city-loc-243 city-loc-257) 22)
  ; 1901,973 -> 1770,931
  (road city-loc-258 city-loc-75)
  (= (road-length city-loc-258 city-loc-75) 14)
  ; 1770,931 -> 1901,973
  (road city-loc-75 city-loc-258)
  (= (road-length city-loc-75 city-loc-258) 14)
  ; 1901,973 -> 1808,1122
  (road city-loc-258 city-loc-201)
  (= (road-length city-loc-258 city-loc-201) 18)
  ; 1808,1122 -> 1901,973
  (road city-loc-201 city-loc-258)
  (= (road-length city-loc-201 city-loc-258) 18)
  ; 3373,1233 -> 3350,1029
  (road city-loc-261 city-loc-179)
  (= (road-length city-loc-261 city-loc-179) 21)
  ; 3350,1029 -> 3373,1233
  (road city-loc-179 city-loc-261)
  (= (road-length city-loc-179 city-loc-261) 21)
  ; 2026,1587 -> 2012,1451
  (road city-loc-262 city-loc-93)
  (= (road-length city-loc-262 city-loc-93) 14)
  ; 2012,1451 -> 2026,1587
  (road city-loc-93 city-loc-262)
  (= (road-length city-loc-93 city-loc-262) 14)
  ; 2026,1587 -> 1896,1569
  (road city-loc-262 city-loc-208)
  (= (road-length city-loc-262 city-loc-208) 14)
  ; 1896,1569 -> 2026,1587
  (road city-loc-208 city-loc-262)
  (= (road-length city-loc-208 city-loc-262) 14)
  ; 54,12 -> 245,20
  (road city-loc-263 city-loc-62)
  (= (road-length city-loc-263 city-loc-62) 20)
  ; 245,20 -> 54,12
  (road city-loc-62 city-loc-263)
  (= (road-length city-loc-62 city-loc-263) 20)
  ; 50,1290 -> 85,1433
  (road city-loc-264 city-loc-139)
  (= (road-length city-loc-264 city-loc-139) 15)
  ; 85,1433 -> 50,1290
  (road city-loc-139 city-loc-264)
  (= (road-length city-loc-139 city-loc-264) 15)
  ; 50,1290 -> 152,1312
  (road city-loc-264 city-loc-246)
  (= (road-length city-loc-264 city-loc-246) 11)
  ; 152,1312 -> 50,1290
  (road city-loc-246 city-loc-264)
  (= (road-length city-loc-246 city-loc-264) 11)
  ; 1646,1234 -> 1644,1351
  (road city-loc-265 city-loc-53)
  (= (road-length city-loc-265 city-loc-53) 12)
  ; 1644,1351 -> 1646,1234
  (road city-loc-53 city-loc-265)
  (= (road-length city-loc-53 city-loc-265) 12)
  ; 1646,1234 -> 1808,1122
  (road city-loc-265 city-loc-201)
  (= (road-length city-loc-265 city-loc-201) 20)
  ; 1808,1122 -> 1646,1234
  (road city-loc-201 city-loc-265)
  (= (road-length city-loc-201 city-loc-265) 20)
  ; 1646,1234 -> 1464,1177
  (road city-loc-265 city-loc-259)
  (= (road-length city-loc-265 city-loc-259) 20)
  ; 1464,1177 -> 1646,1234
  (road city-loc-259 city-loc-265)
  (= (road-length city-loc-259 city-loc-265) 20)
  ; 1884,3162 -> 1920,3012
  (road city-loc-266 city-loc-66)
  (= (road-length city-loc-266 city-loc-66) 16)
  ; 1920,3012 -> 1884,3162
  (road city-loc-66 city-loc-266)
  (= (road-length city-loc-66 city-loc-266) 16)
  ; 1884,3162 -> 1959,3356
  (road city-loc-266 city-loc-130)
  (= (road-length city-loc-266 city-loc-130) 21)
  ; 1959,3356 -> 1884,3162
  (road city-loc-130 city-loc-266)
  (= (road-length city-loc-130 city-loc-266) 21)
  ; 1884,3162 -> 1749,3189
  (road city-loc-266 city-loc-189)
  (= (road-length city-loc-266 city-loc-189) 14)
  ; 1749,3189 -> 1884,3162
  (road city-loc-189 city-loc-266)
  (= (road-length city-loc-189 city-loc-266) 14)
  ; 2073,2684 -> 2175,2580
  (road city-loc-267 city-loc-245)
  (= (road-length city-loc-267 city-loc-245) 15)
  ; 2175,2580 -> 2073,2684
  (road city-loc-245 city-loc-267)
  (= (road-length city-loc-245 city-loc-267) 15)
  ; 216,1857 -> 193,1759
  (road city-loc-268 city-loc-56)
  (= (road-length city-loc-268 city-loc-56) 11)
  ; 193,1759 -> 216,1857
  (road city-loc-56 city-loc-268)
  (= (road-length city-loc-56 city-loc-268) 11)
  ; 864,139 -> 724,113
  (road city-loc-269 city-loc-230)
  (= (road-length city-loc-269 city-loc-230) 15)
  ; 724,113 -> 864,139
  (road city-loc-230 city-loc-269)
  (= (road-length city-loc-230 city-loc-269) 15)
  ; 864,139 -> 840,38
  (road city-loc-269 city-loc-242)
  (= (road-length city-loc-269 city-loc-242) 11)
  ; 840,38 -> 864,139
  (road city-loc-242 city-loc-269)
  (= (road-length city-loc-242 city-loc-269) 11)
  ; 3152,563 -> 3045,401
  (road city-loc-270 city-loc-99)
  (= (road-length city-loc-270 city-loc-99) 20)
  ; 3045,401 -> 3152,563
  (road city-loc-99 city-loc-270)
  (= (road-length city-loc-99 city-loc-270) 20)
  ; 3152,563 -> 3225,720
  (road city-loc-270 city-loc-104)
  (= (road-length city-loc-270 city-loc-104) 18)
  ; 3225,720 -> 3152,563
  (road city-loc-104 city-loc-270)
  (= (road-length city-loc-104 city-loc-270) 18)
  ; 2462,288 -> 2479,473
  (road city-loc-271 city-loc-119)
  (= (road-length city-loc-271 city-loc-119) 19)
  ; 2479,473 -> 2462,288
  (road city-loc-119 city-loc-271)
  (= (road-length city-loc-119 city-loc-271) 19)
  ; 2462,288 -> 2582,295
  (road city-loc-271 city-loc-248)
  (= (road-length city-loc-271 city-loc-248) 12)
  ; 2582,295 -> 2462,288
  (road city-loc-248 city-loc-271)
  (= (road-length city-loc-248 city-loc-271) 12)
  ; 1926,2781 -> 1830,2599
  (road city-loc-272 city-loc-114)
  (= (road-length city-loc-272 city-loc-114) 21)
  ; 1830,2599 -> 1926,2781
  (road city-loc-114 city-loc-272)
  (= (road-length city-loc-114 city-loc-272) 21)
  ; 1926,2781 -> 2073,2684
  (road city-loc-272 city-loc-267)
  (= (road-length city-loc-272 city-loc-267) 18)
  ; 2073,2684 -> 1926,2781
  (road city-loc-267 city-loc-272)
  (= (road-length city-loc-267 city-loc-272) 18)
  ; 2253,7 -> 2312,104
  (road city-loc-273 city-loc-204)
  (= (road-length city-loc-273 city-loc-204) 12)
  ; 2312,104 -> 2253,7
  (road city-loc-204 city-loc-273)
  (= (road-length city-loc-204 city-loc-273) 12)
  ; 2253,7 -> 2060,73
  (road city-loc-273 city-loc-228)
  (= (road-length city-loc-273 city-loc-228) 21)
  ; 2060,73 -> 2253,7
  (road city-loc-228 city-loc-273)
  (= (road-length city-loc-228 city-loc-273) 21)
  ; 1110,706 -> 1201,647
  (road city-loc-274 city-loc-3)
  (= (road-length city-loc-274 city-loc-3) 11)
  ; 1201,647 -> 1110,706
  (road city-loc-3 city-loc-274)
  (= (road-length city-loc-3 city-loc-274) 11)
  ; 1110,706 -> 1241,805
  (road city-loc-274 city-loc-169)
  (= (road-length city-loc-274 city-loc-169) 17)
  ; 1241,805 -> 1110,706
  (road city-loc-169 city-loc-274)
  (= (road-length city-loc-169 city-loc-274) 17)
  ; 1110,706 -> 993,568
  (road city-loc-274 city-loc-231)
  (= (road-length city-loc-274 city-loc-231) 19)
  ; 993,568 -> 1110,706
  (road city-loc-231 city-loc-274)
  (= (road-length city-loc-231 city-loc-274) 19)
  ; 1693,1726 -> 1542,1663
  (road city-loc-275 city-loc-234)
  (= (road-length city-loc-275 city-loc-234) 17)
  ; 1542,1663 -> 1693,1726
  (road city-loc-234 city-loc-275)
  (= (road-length city-loc-234 city-loc-275) 17)
  ; 2498,1241 -> 2514,1037
  (road city-loc-276 city-loc-2)
  (= (road-length city-loc-276 city-loc-2) 21)
  ; 2514,1037 -> 2498,1241
  (road city-loc-2 city-loc-276)
  (= (road-length city-loc-2 city-loc-276) 21)
  ; 2498,1241 -> 2576,1405
  (road city-loc-276 city-loc-9)
  (= (road-length city-loc-276 city-loc-9) 19)
  ; 2576,1405 -> 2498,1241
  (road city-loc-9 city-loc-276)
  (= (road-length city-loc-9 city-loc-276) 19)
  ; 2498,1241 -> 2333,1317
  (road city-loc-276 city-loc-45)
  (= (road-length city-loc-276 city-loc-45) 19)
  ; 2333,1317 -> 2498,1241
  (road city-loc-45 city-loc-276)
  (= (road-length city-loc-45 city-loc-276) 19)
  ; 1076,2557 -> 886,2578
  (road city-loc-277 city-loc-68)
  (= (road-length city-loc-277 city-loc-68) 20)
  ; 886,2578 -> 1076,2557
  (road city-loc-68 city-loc-277)
  (= (road-length city-loc-68 city-loc-277) 20)
  ; 1076,2557 -> 1098,2454
  (road city-loc-277 city-loc-215)
  (= (road-length city-loc-277 city-loc-215) 11)
  ; 1098,2454 -> 1076,2557
  (road city-loc-215 city-loc-277)
  (= (road-length city-loc-215 city-loc-277) 11)
  ; 1076,2557 -> 1270,2538
  (road city-loc-277 city-loc-236)
  (= (road-length city-loc-277 city-loc-236) 20)
  ; 1270,2538 -> 1076,2557
  (road city-loc-236 city-loc-277)
  (= (road-length city-loc-236 city-loc-277) 20)
  ; 388,3002 -> 486,3166
  (road city-loc-278 city-loc-8)
  (= (road-length city-loc-278 city-loc-8) 20)
  ; 486,3166 -> 388,3002
  (road city-loc-8 city-loc-278)
  (= (road-length city-loc-8 city-loc-278) 20)
  ; 388,3002 -> 366,3195
  (road city-loc-278 city-loc-23)
  (= (road-length city-loc-278 city-loc-23) 20)
  ; 366,3195 -> 388,3002
  (road city-loc-23 city-loc-278)
  (= (road-length city-loc-23 city-loc-278) 20)
  ; 388,3002 -> 483,2937
  (road city-loc-278 city-loc-210)
  (= (road-length city-loc-278 city-loc-210) 12)
  ; 483,2937 -> 388,3002
  (road city-loc-210 city-loc-278)
  (= (road-length city-loc-210 city-loc-278) 12)
  ; 2269,982 -> 2375,844
  (road city-loc-279 city-loc-41)
  (= (road-length city-loc-279 city-loc-41) 18)
  ; 2375,844 -> 2269,982
  (road city-loc-41 city-loc-279)
  (= (road-length city-loc-41 city-loc-279) 18)
  ; 2269,982 -> 2118,927
  (road city-loc-279 city-loc-238)
  (= (road-length city-loc-279 city-loc-238) 17)
  ; 2118,927 -> 2269,982
  (road city-loc-238 city-loc-279)
  (= (road-length city-loc-238 city-loc-279) 17)
  ; 243,2853 -> 343,2694
  (road city-loc-280 city-loc-132)
  (= (road-length city-loc-280 city-loc-132) 19)
  ; 343,2694 -> 243,2853
  (road city-loc-132 city-loc-280)
  (= (road-length city-loc-132 city-loc-280) 19)
  ; 243,2853 -> 143,2751
  (road city-loc-280 city-loc-147)
  (= (road-length city-loc-280 city-loc-147) 15)
  ; 143,2751 -> 243,2853
  (road city-loc-147 city-loc-280)
  (= (road-length city-loc-147 city-loc-280) 15)
  ; 243,2853 -> 388,3002
  (road city-loc-280 city-loc-278)
  (= (road-length city-loc-280 city-loc-278) 21)
  ; 388,3002 -> 243,2853
  (road city-loc-278 city-loc-280)
  (= (road-length city-loc-278 city-loc-280) 21)
  ; 485,61 -> 397,8
  (road city-loc-281 city-loc-14)
  (= (road-length city-loc-281 city-loc-14) 11)
  ; 397,8 -> 485,61
  (road city-loc-14 city-loc-281)
  (= (road-length city-loc-14 city-loc-281) 11)
  ; 485,61 -> 618,65
  (road city-loc-281 city-loc-35)
  (= (road-length city-loc-281 city-loc-35) 14)
  ; 618,65 -> 485,61
  (road city-loc-35 city-loc-281)
  (= (road-length city-loc-35 city-loc-281) 14)
  ; 485,61 -> 313,133
  (road city-loc-281 city-loc-101)
  (= (road-length city-loc-281 city-loc-101) 19)
  ; 313,133 -> 485,61
  (road city-loc-101 city-loc-281)
  (= (road-length city-loc-101 city-loc-281) 19)
  ; 485,61 -> 557,240
  (road city-loc-281 city-loc-150)
  (= (road-length city-loc-281 city-loc-150) 20)
  ; 557,240 -> 485,61
  (road city-loc-150 city-loc-281)
  (= (road-length city-loc-150 city-loc-281) 20)
  ; 485,61 -> 449,215
  (road city-loc-281 city-loc-152)
  (= (road-length city-loc-281 city-loc-152) 16)
  ; 449,215 -> 485,61
  (road city-loc-152 city-loc-281)
  (= (road-length city-loc-152 city-loc-281) 16)
  ; 1462,157 -> 1450,310
  (road city-loc-282 city-loc-18)
  (= (road-length city-loc-282 city-loc-18) 16)
  ; 1450,310 -> 1462,157
  (road city-loc-18 city-loc-282)
  (= (road-length city-loc-18 city-loc-282) 16)
  ; 1462,157 -> 1365,216
  (road city-loc-282 city-loc-38)
  (= (road-length city-loc-282 city-loc-38) 12)
  ; 1365,216 -> 1462,157
  (road city-loc-38 city-loc-282)
  (= (road-length city-loc-38 city-loc-282) 12)
  ; 1462,157 -> 1477,32
  (road city-loc-282 city-loc-48)
  (= (road-length city-loc-282 city-loc-48) 13)
  ; 1477,32 -> 1462,157
  (road city-loc-48 city-loc-282)
  (= (road-length city-loc-48 city-loc-282) 13)
  ; 1462,157 -> 1615,114
  (road city-loc-282 city-loc-182)
  (= (road-length city-loc-282 city-loc-182) 16)
  ; 1615,114 -> 1462,157
  (road city-loc-182 city-loc-282)
  (= (road-length city-loc-182 city-loc-282) 16)
  ; 89,2962 -> 32,3116
  (road city-loc-283 city-loc-126)
  (= (road-length city-loc-283 city-loc-126) 17)
  ; 32,3116 -> 89,2962
  (road city-loc-126 city-loc-283)
  (= (road-length city-loc-126 city-loc-283) 17)
  ; 89,2962 -> 243,2853
  (road city-loc-283 city-loc-280)
  (= (road-length city-loc-283 city-loc-280) 19)
  ; 243,2853 -> 89,2962
  (road city-loc-280 city-loc-283)
  (= (road-length city-loc-280 city-loc-283) 19)
  ; 1101,2289 -> 1210,2261
  (road city-loc-284 city-loc-61)
  (= (road-length city-loc-284 city-loc-61) 12)
  ; 1210,2261 -> 1101,2289
  (road city-loc-61 city-loc-284)
  (= (road-length city-loc-61 city-loc-284) 12)
  ; 1101,2289 -> 1098,2454
  (road city-loc-284 city-loc-215)
  (= (road-length city-loc-284 city-loc-215) 17)
  ; 1098,2454 -> 1101,2289
  (road city-loc-215 city-loc-284)
  (= (road-length city-loc-215 city-loc-284) 17)
  ; 1082,2718 -> 999,2780
  (road city-loc-285 city-loc-239)
  (= (road-length city-loc-285 city-loc-239) 11)
  ; 999,2780 -> 1082,2718
  (road city-loc-239 city-loc-285)
  (= (road-length city-loc-239 city-loc-285) 11)
  ; 1082,2718 -> 1076,2557
  (road city-loc-285 city-loc-277)
  (= (road-length city-loc-285 city-loc-277) 17)
  ; 1076,2557 -> 1082,2718
  (road city-loc-277 city-loc-285)
  (= (road-length city-loc-277 city-loc-285) 17)
  ; 830,856 -> 932,865
  (road city-loc-286 city-loc-17)
  (= (road-length city-loc-286 city-loc-17) 11)
  ; 932,865 -> 830,856
  (road city-loc-17 city-loc-286)
  (= (road-length city-loc-17 city-loc-286) 11)
  ; 1590,2160 -> 1775,2110
  (road city-loc-287 city-loc-12)
  (= (road-length city-loc-287 city-loc-12) 20)
  ; 1775,2110 -> 1590,2160
  (road city-loc-12 city-loc-287)
  (= (road-length city-loc-12 city-loc-287) 20)
  ; 1590,2160 -> 1615,2312
  (road city-loc-287 city-loc-159)
  (= (road-length city-loc-287 city-loc-159) 16)
  ; 1615,2312 -> 1590,2160
  (road city-loc-159 city-loc-287)
  (= (road-length city-loc-159 city-loc-287) 16)
  ; 1590,2160 -> 1506,2046
  (road city-loc-287 city-loc-171)
  (= (road-length city-loc-287 city-loc-171) 15)
  ; 1506,2046 -> 1590,2160
  (road city-loc-171 city-loc-287)
  (= (road-length city-loc-171 city-loc-287) 15)
  ; 1590,2160 -> 1612,1978
  (road city-loc-287 city-loc-202)
  (= (road-length city-loc-287 city-loc-202) 19)
  ; 1612,1978 -> 1590,2160
  (road city-loc-202 city-loc-287)
  (= (road-length city-loc-202 city-loc-287) 19)
  ; 1590,2160 -> 1712,2198
  (road city-loc-287 city-loc-253)
  (= (road-length city-loc-287 city-loc-253) 13)
  ; 1712,2198 -> 1590,2160
  (road city-loc-253 city-loc-287)
  (= (road-length city-loc-253 city-loc-287) 13)
  ; 2199,1168 -> 2333,1317
  (road city-loc-288 city-loc-45)
  (= (road-length city-loc-288 city-loc-45) 20)
  ; 2333,1317 -> 2199,1168
  (road city-loc-45 city-loc-288)
  (= (road-length city-loc-45 city-loc-288) 20)
  ; 2199,1168 -> 2269,982
  (road city-loc-288 city-loc-279)
  (= (road-length city-loc-288 city-loc-279) 20)
  ; 2269,982 -> 2199,1168
  (road city-loc-279 city-loc-288)
  (= (road-length city-loc-279 city-loc-288) 20)
  ; 3261,1378 -> 3110,1509
  (road city-loc-289 city-loc-79)
  (= (road-length city-loc-289 city-loc-79) 20)
  ; 3110,1509 -> 3261,1378
  (road city-loc-79 city-loc-289)
  (= (road-length city-loc-79 city-loc-289) 20)
  ; 3261,1378 -> 3373,1233
  (road city-loc-289 city-loc-261)
  (= (road-length city-loc-289 city-loc-261) 19)
  ; 3373,1233 -> 3261,1378
  (road city-loc-261 city-loc-289)
  (= (road-length city-loc-261 city-loc-289) 19)
  ; 3068,1134 -> 3098,1236
  (road city-loc-290 city-loc-103)
  (= (road-length city-loc-290 city-loc-103) 11)
  ; 3098,1236 -> 3068,1134
  (road city-loc-103 city-loc-290)
  (= (road-length city-loc-103 city-loc-290) 11)
  ; 3068,1134 -> 3067,1001
  (road city-loc-290 city-loc-105)
  (= (road-length city-loc-290 city-loc-105) 14)
  ; 3067,1001 -> 3068,1134
  (road city-loc-105 city-loc-290)
  (= (road-length city-loc-105 city-loc-290) 14)
  ; 3068,1134 -> 2960,1155
  (road city-loc-290 city-loc-141)
  (= (road-length city-loc-290 city-loc-141) 11)
  ; 2960,1155 -> 3068,1134
  (road city-loc-141 city-loc-290)
  (= (road-length city-loc-141 city-loc-290) 11)
  ; 3068,1134 -> 2948,1277
  (road city-loc-290 city-loc-193)
  (= (road-length city-loc-290 city-loc-193) 19)
  ; 2948,1277 -> 3068,1134
  (road city-loc-193 city-loc-290)
  (= (road-length city-loc-193 city-loc-290) 19)
  ; 3068,1134 -> 2946,1011
  (road city-loc-290 city-loc-256)
  (= (road-length city-loc-290 city-loc-256) 18)
  ; 2946,1011 -> 3068,1134
  (road city-loc-256 city-loc-290)
  (= (road-length city-loc-256 city-loc-290) 18)
  ; 288,3071 -> 366,3195
  (road city-loc-291 city-loc-23)
  (= (road-length city-loc-291 city-loc-23) 15)
  ; 366,3195 -> 288,3071
  (road city-loc-23 city-loc-291)
  (= (road-length city-loc-23 city-loc-291) 15)
  ; 288,3071 -> 388,3002
  (road city-loc-291 city-loc-278)
  (= (road-length city-loc-291 city-loc-278) 13)
  ; 388,3002 -> 288,3071
  (road city-loc-278 city-loc-291)
  (= (road-length city-loc-278 city-loc-291) 13)
  ; 935,2932 -> 857,3093
  (road city-loc-292 city-loc-37)
  (= (road-length city-loc-292 city-loc-37) 18)
  ; 857,3093 -> 935,2932
  (road city-loc-37 city-loc-292)
  (= (road-length city-loc-37 city-loc-292) 18)
  ; 935,2932 -> 999,2780
  (road city-loc-292 city-loc-239)
  (= (road-length city-loc-292 city-loc-239) 17)
  ; 999,2780 -> 935,2932
  (road city-loc-239 city-loc-292)
  (= (road-length city-loc-239 city-loc-292) 17)
  ; 827,727 -> 932,865
  (road city-loc-293 city-loc-17)
  (= (road-length city-loc-293 city-loc-17) 18)
  ; 932,865 -> 827,727
  (road city-loc-17 city-loc-293)
  (= (road-length city-loc-17 city-loc-293) 18)
  ; 827,727 -> 778,580
  (road city-loc-293 city-loc-19)
  (= (road-length city-loc-293 city-loc-19) 16)
  ; 778,580 -> 827,727
  (road city-loc-19 city-loc-293)
  (= (road-length city-loc-19 city-loc-293) 16)
  ; 827,727 -> 663,691
  (road city-loc-293 city-loc-144)
  (= (road-length city-loc-293 city-loc-144) 17)
  ; 663,691 -> 827,727
  (road city-loc-144 city-loc-293)
  (= (road-length city-loc-144 city-loc-293) 17)
  ; 827,727 -> 830,856
  (road city-loc-293 city-loc-286)
  (= (road-length city-loc-293 city-loc-286) 13)
  ; 830,856 -> 827,727
  (road city-loc-286 city-loc-293)
  (= (road-length city-loc-286 city-loc-293) 13)
  ; 2715,1650 -> 2858,1625
  (road city-loc-294 city-loc-69)
  (= (road-length city-loc-294 city-loc-69) 15)
  ; 2858,1625 -> 2715,1650
  (road city-loc-69 city-loc-294)
  (= (road-length city-loc-69 city-loc-294) 15)
  ; 2715,1650 -> 2612,1696
  (road city-loc-294 city-loc-172)
  (= (road-length city-loc-294 city-loc-172) 12)
  ; 2612,1696 -> 2715,1650
  (road city-loc-172 city-loc-294)
  (= (road-length city-loc-172 city-loc-294) 12)
  ; 2715,1650 -> 2750,1843
  (road city-loc-294 city-loc-183)
  (= (road-length city-loc-294 city-loc-183) 20)
  ; 2750,1843 -> 2715,1650
  (road city-loc-183 city-loc-294)
  (= (road-length city-loc-183 city-loc-294) 20)
  ; 594,1539 -> 482,1577
  (road city-loc-295 city-loc-13)
  (= (road-length city-loc-295 city-loc-13) 12)
  ; 482,1577 -> 594,1539
  (road city-loc-13 city-loc-295)
  (= (road-length city-loc-13 city-loc-295) 12)
  ; 594,1539 -> 486,1392
  (road city-loc-295 city-loc-138)
  (= (road-length city-loc-295 city-loc-138) 19)
  ; 486,1392 -> 594,1539
  (road city-loc-138 city-loc-295)
  (= (road-length city-loc-138 city-loc-295) 19)
  ; 594,1539 -> 741,1691
  (road city-loc-295 city-loc-222)
  (= (road-length city-loc-295 city-loc-222) 22)
  ; 741,1691 -> 594,1539
  (road city-loc-222 city-loc-295)
  (= (road-length city-loc-222 city-loc-295) 22)
  ; 1348,1179 -> 1231,1249
  (road city-loc-296 city-loc-20)
  (= (road-length city-loc-296 city-loc-20) 14)
  ; 1231,1249 -> 1348,1179
  (road city-loc-20 city-loc-296)
  (= (road-length city-loc-20 city-loc-296) 14)
  ; 1348,1179 -> 1161,1157
  (road city-loc-296 city-loc-175)
  (= (road-length city-loc-296 city-loc-175) 19)
  ; 1161,1157 -> 1348,1179
  (road city-loc-175 city-loc-296)
  (= (road-length city-loc-175 city-loc-296) 19)
  ; 1348,1179 -> 1363,973
  (road city-loc-296 city-loc-207)
  (= (road-length city-loc-296 city-loc-207) 21)
  ; 1363,973 -> 1348,1179
  (road city-loc-207 city-loc-296)
  (= (road-length city-loc-207 city-loc-296) 21)
  ; 1348,1179 -> 1464,1177
  (road city-loc-296 city-loc-259)
  (= (road-length city-loc-296 city-loc-259) 12)
  ; 1464,1177 -> 1348,1179
  (road city-loc-259 city-loc-296)
  (= (road-length city-loc-259 city-loc-296) 12)
  ; 2118,1241 -> 2234,1383
  (road city-loc-297 city-loc-170)
  (= (road-length city-loc-297 city-loc-170) 19)
  ; 2234,1383 -> 2118,1241
  (road city-loc-170 city-loc-297)
  (= (road-length city-loc-170 city-loc-297) 19)
  ; 2118,1241 -> 2199,1168
  (road city-loc-297 city-loc-288)
  (= (road-length city-loc-297 city-loc-288) 11)
  ; 2199,1168 -> 2118,1241
  (road city-loc-288 city-loc-297)
  (= (road-length city-loc-288 city-loc-297) 11)
  ; 2182,1032 -> 2118,927
  (road city-loc-298 city-loc-238)
  (= (road-length city-loc-298 city-loc-238) 13)
  ; 2118,927 -> 2182,1032
  (road city-loc-238 city-loc-298)
  (= (road-length city-loc-238 city-loc-298) 13)
  ; 2182,1032 -> 2269,982
  (road city-loc-298 city-loc-279)
  (= (road-length city-loc-298 city-loc-279) 10)
  ; 2269,982 -> 2182,1032
  (road city-loc-279 city-loc-298)
  (= (road-length city-loc-279 city-loc-298) 10)
  ; 2182,1032 -> 2199,1168
  (road city-loc-298 city-loc-288)
  (= (road-length city-loc-298 city-loc-288) 14)
  ; 2199,1168 -> 2182,1032
  (road city-loc-288 city-loc-298)
  (= (road-length city-loc-288 city-loc-298) 14)
  ; 2609,891 -> 2514,1037
  (road city-loc-299 city-loc-2)
  (= (road-length city-loc-299 city-loc-2) 18)
  ; 2514,1037 -> 2609,891
  (road city-loc-2 city-loc-299)
  (= (road-length city-loc-2 city-loc-299) 18)
  ; 2609,891 -> 2514,850
  (road city-loc-299 city-loc-143)
  (= (road-length city-loc-299 city-loc-143) 11)
  ; 2514,850 -> 2609,891
  (road city-loc-143 city-loc-299)
  (= (road-length city-loc-143 city-loc-299) 11)
  ; 2609,891 -> 2489,736
  (road city-loc-299 city-loc-151)
  (= (road-length city-loc-299 city-loc-151) 20)
  ; 2489,736 -> 2609,891
  (road city-loc-151 city-loc-299)
  (= (road-length city-loc-151 city-loc-299) 20)
  ; 2131,1375 -> 2333,1317
  (road city-loc-300 city-loc-45)
  (= (road-length city-loc-300 city-loc-45) 21)
  ; 2333,1317 -> 2131,1375
  (road city-loc-45 city-loc-300)
  (= (road-length city-loc-45 city-loc-300) 21)
  ; 2131,1375 -> 2012,1451
  (road city-loc-300 city-loc-93)
  (= (road-length city-loc-300 city-loc-93) 15)
  ; 2012,1451 -> 2131,1375
  (road city-loc-93 city-loc-300)
  (= (road-length city-loc-93 city-loc-300) 15)
  ; 2131,1375 -> 2234,1383
  (road city-loc-300 city-loc-170)
  (= (road-length city-loc-300 city-loc-170) 11)
  ; 2234,1383 -> 2131,1375
  (road city-loc-170 city-loc-300)
  (= (road-length city-loc-170 city-loc-300) 11)
  ; 2131,1375 -> 2118,1241
  (road city-loc-300 city-loc-297)
  (= (road-length city-loc-300 city-loc-297) 14)
  ; 2118,1241 -> 2131,1375
  (road city-loc-297 city-loc-300)
  (= (road-length city-loc-297 city-loc-300) 14)
  ; 73,1101 -> 251,1137
  (road city-loc-301 city-loc-113)
  (= (road-length city-loc-301 city-loc-113) 19)
  ; 251,1137 -> 73,1101
  (road city-loc-113 city-loc-301)
  (= (road-length city-loc-113 city-loc-301) 19)
  ; 73,1101 -> 218,1001
  (road city-loc-301 city-loc-250)
  (= (road-length city-loc-301 city-loc-250) 18)
  ; 218,1001 -> 73,1101
  (road city-loc-250 city-loc-301)
  (= (road-length city-loc-250 city-loc-301) 18)
  ; 73,1101 -> 50,1290
  (road city-loc-301 city-loc-264)
  (= (road-length city-loc-301 city-loc-264) 19)
  ; 50,1290 -> 73,1101
  (road city-loc-264 city-loc-301)
  (= (road-length city-loc-264 city-loc-301) 19)
  ; 3078,3309 -> 3211,3316
  (road city-loc-302 city-loc-91)
  (= (road-length city-loc-302 city-loc-91) 14)
  ; 3211,3316 -> 3078,3309
  (road city-loc-91 city-loc-302)
  (= (road-length city-loc-91 city-loc-302) 14)
  ; 3078,3309 -> 2924,3365
  (road city-loc-302 city-loc-122)
  (= (road-length city-loc-302 city-loc-122) 17)
  ; 2924,3365 -> 3078,3309
  (road city-loc-122 city-loc-302)
  (= (road-length city-loc-122 city-loc-302) 17)
  ; 1143,352 -> 1311,324
  (road city-loc-303 city-loc-49)
  (= (road-length city-loc-303 city-loc-49) 17)
  ; 1311,324 -> 1143,352
  (road city-loc-49 city-loc-303)
  (= (road-length city-loc-49 city-loc-303) 17)
  ; 1143,352 -> 1186,243
  (road city-loc-303 city-loc-153)
  (= (road-length city-loc-303 city-loc-153) 12)
  ; 1186,243 -> 1143,352
  (road city-loc-153 city-loc-303)
  (= (road-length city-loc-153 city-loc-303) 12)
  ; 2365,953 -> 2514,1037
  (road city-loc-304 city-loc-2)
  (= (road-length city-loc-304 city-loc-2) 18)
  ; 2514,1037 -> 2365,953
  (road city-loc-2 city-loc-304)
  (= (road-length city-loc-2 city-loc-304) 18)
  ; 2365,953 -> 2375,844
  (road city-loc-304 city-loc-41)
  (= (road-length city-loc-304 city-loc-41) 11)
  ; 2375,844 -> 2365,953
  (road city-loc-41 city-loc-304)
  (= (road-length city-loc-41 city-loc-304) 11)
  ; 2365,953 -> 2514,850
  (road city-loc-304 city-loc-143)
  (= (road-length city-loc-304 city-loc-143) 19)
  ; 2514,850 -> 2365,953
  (road city-loc-143 city-loc-304)
  (= (road-length city-loc-143 city-loc-304) 19)
  ; 2365,953 -> 2269,982
  (road city-loc-304 city-loc-279)
  (= (road-length city-loc-304 city-loc-279) 10)
  ; 2269,982 -> 2365,953
  (road city-loc-279 city-loc-304)
  (= (road-length city-loc-279 city-loc-304) 10)
  ; 2365,953 -> 2182,1032
  (road city-loc-304 city-loc-298)
  (= (road-length city-loc-304 city-loc-298) 20)
  ; 2182,1032 -> 2365,953
  (road city-loc-298 city-loc-304)
  (= (road-length city-loc-298 city-loc-304) 20)
  ; 2876,526 -> 2773,626
  (road city-loc-305 city-loc-86)
  (= (road-length city-loc-305 city-loc-86) 15)
  ; 2773,626 -> 2876,526
  (road city-loc-86 city-loc-305)
  (= (road-length city-loc-86 city-loc-305) 15)
  ; 2876,526 -> 3045,401
  (road city-loc-305 city-loc-99)
  (= (road-length city-loc-305 city-loc-99) 21)
  ; 3045,401 -> 2876,526
  (road city-loc-99 city-loc-305)
  (= (road-length city-loc-99 city-loc-305) 21)
  ; 2876,526 -> 2677,474
  (road city-loc-305 city-loc-136)
  (= (road-length city-loc-305 city-loc-136) 21)
  ; 2677,474 -> 2876,526
  (road city-loc-136 city-loc-305)
  (= (road-length city-loc-136 city-loc-305) 21)
  ; 2876,526 -> 2905,637
  (road city-loc-305 city-loc-197)
  (= (road-length city-loc-305 city-loc-197) 12)
  ; 2905,637 -> 2876,526
  (road city-loc-197 city-loc-305)
  (= (road-length city-loc-197 city-loc-305) 12)
  ; 1381,2155 -> 1210,2261
  (road city-loc-306 city-loc-61)
  (= (road-length city-loc-306 city-loc-61) 21)
  ; 1210,2261 -> 1381,2155
  (road city-loc-61 city-loc-306)
  (= (road-length city-loc-61 city-loc-306) 21)
  ; 1381,2155 -> 1284,1998
  (road city-loc-306 city-loc-110)
  (= (road-length city-loc-306 city-loc-110) 19)
  ; 1284,1998 -> 1381,2155
  (road city-loc-110 city-loc-306)
  (= (road-length city-loc-110 city-loc-306) 19)
  ; 1381,2155 -> 1506,2046
  (road city-loc-306 city-loc-171)
  (= (road-length city-loc-306 city-loc-171) 17)
  ; 1506,2046 -> 1381,2155
  (road city-loc-171 city-loc-306)
  (= (road-length city-loc-171 city-loc-306) 17)
  ; 1381,2155 -> 1590,2160
  (road city-loc-306 city-loc-287)
  (= (road-length city-loc-306 city-loc-287) 21)
  ; 1590,2160 -> 1381,2155
  (road city-loc-287 city-loc-306)
  (= (road-length city-loc-287 city-loc-306) 21)
  ; 3003,2495 -> 2950,2307
  (road city-loc-307 city-loc-51)
  (= (road-length city-loc-307 city-loc-51) 20)
  ; 2950,2307 -> 3003,2495
  (road city-loc-51 city-loc-307)
  (= (road-length city-loc-51 city-loc-307) 20)
  ; 3003,2495 -> 3054,2383
  (road city-loc-307 city-loc-240)
  (= (road-length city-loc-307 city-loc-240) 13)
  ; 3054,2383 -> 3003,2495
  (road city-loc-240 city-loc-307)
  (= (road-length city-loc-240 city-loc-307) 13)
  ; 3003,2495 -> 3012,2664
  (road city-loc-307 city-loc-260)
  (= (road-length city-loc-307 city-loc-260) 17)
  ; 3012,2664 -> 3003,2495
  (road city-loc-260 city-loc-307)
  (= (road-length city-loc-260 city-loc-307) 17)
  ; 920,964 -> 932,865
  (road city-loc-308 city-loc-17)
  (= (road-length city-loc-308 city-loc-17) 10)
  ; 932,865 -> 920,964
  (road city-loc-17 city-loc-308)
  (= (road-length city-loc-17 city-loc-308) 10)
  ; 920,964 -> 830,856
  (road city-loc-308 city-loc-286)
  (= (road-length city-loc-308 city-loc-286) 15)
  ; 830,856 -> 920,964
  (road city-loc-286 city-loc-308)
  (= (road-length city-loc-286 city-loc-308) 15)
  ; 336,2328 -> 142,2276
  (road city-loc-309 city-loc-118)
  (= (road-length city-loc-309 city-loc-118) 21)
  ; 142,2276 -> 336,2328
  (road city-loc-118 city-loc-309)
  (= (road-length city-loc-118 city-loc-309) 21)
  ; 336,2328 -> 365,2492
  (road city-loc-309 city-loc-251)
  (= (road-length city-loc-309 city-loc-251) 17)
  ; 365,2492 -> 336,2328
  (road city-loc-251 city-loc-309)
  (= (road-length city-loc-251 city-loc-309) 17)
  ; 2008,278 -> 2123,450
  (road city-loc-310 city-loc-134)
  (= (road-length city-loc-310 city-loc-134) 21)
  ; 2123,450 -> 2008,278
  (road city-loc-134 city-loc-310)
  (= (road-length city-loc-134 city-loc-310) 21)
  ; 2008,278 -> 2144,232
  (road city-loc-310 city-loc-142)
  (= (road-length city-loc-310 city-loc-142) 15)
  ; 2144,232 -> 2008,278
  (road city-loc-142 city-loc-310)
  (= (road-length city-loc-142 city-loc-310) 15)
  ; 2008,278 -> 2060,73
  (road city-loc-310 city-loc-228)
  (= (road-length city-loc-310 city-loc-228) 22)
  ; 2060,73 -> 2008,278
  (road city-loc-228 city-loc-310)
  (= (road-length city-loc-228 city-loc-310) 22)
  ; 418,568 -> 520,462
  (road city-loc-311 city-loc-59)
  (= (road-length city-loc-311 city-loc-59) 15)
  ; 520,462 -> 418,568
  (road city-loc-59 city-loc-311)
  (= (road-length city-loc-59 city-loc-311) 15)
  ; 418,568 -> 381,674
  (road city-loc-311 city-loc-80)
  (= (road-length city-loc-311 city-loc-80) 12)
  ; 381,674 -> 418,568
  (road city-loc-80 city-loc-311)
  (= (road-length city-loc-80 city-loc-311) 12)
  ; 418,568 -> 285,638
  (road city-loc-311 city-loc-133)
  (= (road-length city-loc-311 city-loc-133) 15)
  ; 285,638 -> 418,568
  (road city-loc-133 city-loc-311)
  (= (road-length city-loc-133 city-loc-311) 15)
  ; 418,568 -> 552,718
  (road city-loc-311 city-loc-191)
  (= (road-length city-loc-311 city-loc-191) 21)
  ; 552,718 -> 418,568
  (road city-loc-191 city-loc-311)
  (= (road-length city-loc-191 city-loc-311) 21)
  ; 3357,1712 -> 3211,1783
  (road city-loc-312 city-loc-194)
  (= (road-length city-loc-312 city-loc-194) 17)
  ; 3211,1783 -> 3357,1712
  (road city-loc-194 city-loc-312)
  (= (road-length city-loc-194 city-loc-312) 17)
  ; 3357,1712 -> 3279,1631
  (road city-loc-312 city-loc-237)
  (= (road-length city-loc-312 city-loc-237) 12)
  ; 3279,1631 -> 3357,1712
  (road city-loc-237 city-loc-312)
  (= (road-length city-loc-237 city-loc-312) 12)
  ; 2003,2020 -> 1853,2045
  (road city-loc-313 city-loc-67)
  (= (road-length city-loc-313 city-loc-67) 16)
  ; 1853,2045 -> 2003,2020
  (road city-loc-67 city-loc-313)
  (= (road-length city-loc-67 city-loc-313) 16)
  ; 2003,2020 -> 1952,1921
  (road city-loc-313 city-loc-77)
  (= (road-length city-loc-313 city-loc-77) 12)
  ; 1952,1921 -> 2003,2020
  (road city-loc-77 city-loc-313)
  (= (road-length city-loc-77 city-loc-313) 12)
  ; 2003,2020 -> 1983,2190
  (road city-loc-313 city-loc-125)
  (= (road-length city-loc-313 city-loc-125) 18)
  ; 1983,2190 -> 2003,2020
  (road city-loc-125 city-loc-313)
  (= (road-length city-loc-125 city-loc-313) 18)
  ; 2003,2020 -> 2187,2067
  (road city-loc-313 city-loc-223)
  (= (road-length city-loc-313 city-loc-223) 19)
  ; 2187,2067 -> 2003,2020
  (road city-loc-223 city-loc-313)
  (= (road-length city-loc-223 city-loc-313) 19)
  ; 1066,227 -> 1107,33
  (road city-loc-314 city-loc-4)
  (= (road-length city-loc-314 city-loc-4) 20)
  ; 1107,33 -> 1066,227
  (road city-loc-4 city-loc-314)
  (= (road-length city-loc-4 city-loc-314) 20)
  ; 1066,227 -> 1186,243
  (road city-loc-314 city-loc-153)
  (= (road-length city-loc-314 city-loc-153) 13)
  ; 1186,243 -> 1066,227
  (road city-loc-153 city-loc-314)
  (= (road-length city-loc-153 city-loc-314) 13)
  ; 1066,227 -> 1143,352
  (road city-loc-314 city-loc-303)
  (= (road-length city-loc-314 city-loc-303) 15)
  ; 1143,352 -> 1066,227
  (road city-loc-303 city-loc-314)
  (= (road-length city-loc-303 city-loc-314) 15)
  ; 2365,1872 -> 2500,1878
  (road city-loc-315 city-loc-127)
  (= (road-length city-loc-315 city-loc-127) 14)
  ; 2500,1878 -> 2365,1872
  (road city-loc-127 city-loc-315)
  (= (road-length city-loc-127 city-loc-315) 14)
  ; 2365,1872 -> 2228,1947
  (road city-loc-315 city-loc-155)
  (= (road-length city-loc-315 city-loc-155) 16)
  ; 2228,1947 -> 2365,1872
  (road city-loc-155 city-loc-315)
  (= (road-length city-loc-155 city-loc-315) 16)
  ; 2365,1872 -> 2443,1786
  (road city-loc-315 city-loc-181)
  (= (road-length city-loc-315 city-loc-181) 12)
  ; 2443,1786 -> 2365,1872
  (road city-loc-181 city-loc-315)
  (= (road-length city-loc-181 city-loc-315) 12)
  ; 219,378 -> 308,308
  (road city-loc-316 city-loc-106)
  (= (road-length city-loc-316 city-loc-106) 12)
  ; 308,308 -> 219,378
  (road city-loc-106 city-loc-316)
  (= (road-length city-loc-106 city-loc-316) 12)
  ; 219,378 -> 99,233
  (road city-loc-316 city-loc-128)
  (= (road-length city-loc-316 city-loc-128) 19)
  ; 99,233 -> 219,378
  (road city-loc-128 city-loc-316)
  (= (road-length city-loc-128 city-loc-316) 19)
  ; 219,378 -> 131,450
  (road city-loc-316 city-loc-174)
  (= (road-length city-loc-316 city-loc-174) 12)
  ; 131,450 -> 219,378
  (road city-loc-174 city-loc-316)
  (= (road-length city-loc-174 city-loc-316) 12)
  ; 40,3368 -> 156,3284
  (road city-loc-317 city-loc-15)
  (= (road-length city-loc-317 city-loc-15) 15)
  ; 156,3284 -> 40,3368
  (road city-loc-15 city-loc-317)
  (= (road-length city-loc-15 city-loc-317) 15)
  ; 798,2329 -> 886,2237
  (road city-loc-318 city-loc-6)
  (= (road-length city-loc-318 city-loc-6) 13)
  ; 886,2237 -> 798,2329
  (road city-loc-6 city-loc-318)
  (= (road-length city-loc-6 city-loc-318) 13)
  ; 798,2329 -> 686,2226
  (road city-loc-318 city-loc-7)
  (= (road-length city-loc-318 city-loc-7) 16)
  ; 686,2226 -> 798,2329
  (road city-loc-7 city-loc-318)
  (= (road-length city-loc-7 city-loc-318) 16)
  ; 798,2329 -> 896,2393
  (road city-loc-318 city-loc-146)
  (= (road-length city-loc-318 city-loc-146) 12)
  ; 896,2393 -> 798,2329
  (road city-loc-146 city-loc-318)
  (= (road-length city-loc-146 city-loc-318) 12)
  ; 798,2329 -> 739,2514
  (road city-loc-318 city-loc-232)
  (= (road-length city-loc-318 city-loc-232) 20)
  ; 739,2514 -> 798,2329
  (road city-loc-232 city-loc-318)
  (= (road-length city-loc-232 city-loc-318) 20)
  ; 567,2073 -> 686,2226
  (road city-loc-320 city-loc-7)
  (= (road-length city-loc-320 city-loc-7) 20)
  ; 686,2226 -> 567,2073
  (road city-loc-7 city-loc-320)
  (= (road-length city-loc-7 city-loc-320) 20)
  ; 567,2073 -> 491,2138
  (road city-loc-320 city-loc-145)
  (= (road-length city-loc-320 city-loc-145) 10)
  ; 491,2138 -> 567,2073
  (road city-loc-145 city-loc-320)
  (= (road-length city-loc-145 city-loc-320) 10)
  ; 567,2073 -> 604,1937
  (road city-loc-320 city-loc-211)
  (= (road-length city-loc-320 city-loc-211) 15)
  ; 604,1937 -> 567,2073
  (road city-loc-211 city-loc-320)
  (= (road-length city-loc-211 city-loc-320) 15)
  ; 567,2073 -> 396,2107
  (road city-loc-320 city-loc-229)
  (= (road-length city-loc-320 city-loc-229) 18)
  ; 396,2107 -> 567,2073
  (road city-loc-229 city-loc-320)
  (= (road-length city-loc-229 city-loc-320) 18)
  ; 3099,2533 -> 3197,2378
  (road city-loc-321 city-loc-149)
  (= (road-length city-loc-321 city-loc-149) 19)
  ; 3197,2378 -> 3099,2533
  (road city-loc-149 city-loc-321)
  (= (road-length city-loc-149 city-loc-321) 19)
  ; 3099,2533 -> 3054,2383
  (road city-loc-321 city-loc-240)
  (= (road-length city-loc-321 city-loc-240) 16)
  ; 3054,2383 -> 3099,2533
  (road city-loc-240 city-loc-321)
  (= (road-length city-loc-240 city-loc-321) 16)
  ; 3099,2533 -> 3012,2664
  (road city-loc-321 city-loc-260)
  (= (road-length city-loc-321 city-loc-260) 16)
  ; 3012,2664 -> 3099,2533
  (road city-loc-260 city-loc-321)
  (= (road-length city-loc-260 city-loc-321) 16)
  ; 3099,2533 -> 3003,2495
  (road city-loc-321 city-loc-307)
  (= (road-length city-loc-321 city-loc-307) 11)
  ; 3003,2495 -> 3099,2533
  (road city-loc-307 city-loc-321)
  (= (road-length city-loc-307 city-loc-321) 11)
  ; 1852,1421 -> 2012,1451
  (road city-loc-322 city-loc-93)
  (= (road-length city-loc-322 city-loc-93) 17)
  ; 2012,1451 -> 1852,1421
  (road city-loc-93 city-loc-322)
  (= (road-length city-loc-93 city-loc-322) 17)
  ; 1852,1421 -> 1736,1491
  (road city-loc-322 city-loc-198)
  (= (road-length city-loc-322 city-loc-198) 14)
  ; 1736,1491 -> 1852,1421
  (road city-loc-198 city-loc-322)
  (= (road-length city-loc-198 city-loc-322) 14)
  ; 1852,1421 -> 1896,1569
  (road city-loc-322 city-loc-208)
  (= (road-length city-loc-322 city-loc-208) 16)
  ; 1896,1569 -> 1852,1421
  (road city-loc-208 city-loc-322)
  (= (road-length city-loc-208 city-loc-322) 16)
  ; 2634,1221 -> 2576,1405
  (road city-loc-323 city-loc-9)
  (= (road-length city-loc-323 city-loc-9) 20)
  ; 2576,1405 -> 2634,1221
  (road city-loc-9 city-loc-323)
  (= (road-length city-loc-9 city-loc-323) 20)
  ; 2634,1221 -> 2743,1172
  (road city-loc-323 city-loc-177)
  (= (road-length city-loc-323 city-loc-177) 12)
  ; 2743,1172 -> 2634,1221
  (road city-loc-177 city-loc-323)
  (= (road-length city-loc-177 city-loc-323) 12)
  ; 2634,1221 -> 2780,1331
  (road city-loc-323 city-loc-200)
  (= (road-length city-loc-323 city-loc-200) 19)
  ; 2780,1331 -> 2634,1221
  (road city-loc-200 city-loc-323)
  (= (road-length city-loc-200 city-loc-323) 19)
  ; 2634,1221 -> 2498,1241
  (road city-loc-323 city-loc-276)
  (= (road-length city-loc-323 city-loc-276) 14)
  ; 2498,1241 -> 2634,1221
  (road city-loc-276 city-loc-323)
  (= (road-length city-loc-276 city-loc-323) 14)
  ; 576,3220 -> 486,3166
  (road city-loc-324 city-loc-8)
  (= (road-length city-loc-324 city-loc-8) 11)
  ; 486,3166 -> 576,3220
  (road city-loc-8 city-loc-324)
  (= (road-length city-loc-8 city-loc-324) 11)
  ; 576,3220 -> 366,3195
  (road city-loc-324 city-loc-23)
  (= (road-length city-loc-324 city-loc-23) 22)
  ; 366,3195 -> 576,3220
  (road city-loc-23 city-loc-324)
  (= (road-length city-loc-23 city-loc-324) 22)
  ; 576,3220 -> 566,3347
  (road city-loc-324 city-loc-243)
  (= (road-length city-loc-324 city-loc-243) 13)
  ; 566,3347 -> 576,3220
  (road city-loc-243 city-loc-324)
  (= (road-length city-loc-243 city-loc-324) 13)
  ; 576,3220 -> 761,3265
  (road city-loc-324 city-loc-257)
  (= (road-length city-loc-324 city-loc-257) 19)
  ; 761,3265 -> 576,3220
  (road city-loc-257 city-loc-324)
  (= (road-length city-loc-257 city-loc-324) 19)
  ; 3100,2727 -> 3200,2861
  (road city-loc-325 city-loc-148)
  (= (road-length city-loc-325 city-loc-148) 17)
  ; 3200,2861 -> 3100,2727
  (road city-loc-148 city-loc-325)
  (= (road-length city-loc-148 city-loc-325) 17)
  ; 3100,2727 -> 3012,2664
  (road city-loc-325 city-loc-260)
  (= (road-length city-loc-325 city-loc-260) 11)
  ; 3012,2664 -> 3100,2727
  (road city-loc-260 city-loc-325)
  (= (road-length city-loc-260 city-loc-325) 11)
  ; 3100,2727 -> 3099,2533
  (road city-loc-325 city-loc-321)
  (= (road-length city-loc-325 city-loc-321) 20)
  ; 3099,2533 -> 3100,2727
  (road city-loc-321 city-loc-325)
  (= (road-length city-loc-321 city-loc-325) 20)
  ; 2216,1726 -> 2130,1798
  (road city-loc-326 city-loc-140)
  (= (road-length city-loc-326 city-loc-140) 12)
  ; 2130,1798 -> 2216,1726
  (road city-loc-140 city-loc-326)
  (= (road-length city-loc-140 city-loc-326) 12)
  ; 2216,1726 -> 2365,1872
  (road city-loc-326 city-loc-315)
  (= (road-length city-loc-326 city-loc-315) 21)
  ; 2365,1872 -> 2216,1726
  (road city-loc-315 city-loc-326)
  (= (road-length city-loc-315 city-loc-326) 21)
  ; 2163,3296 -> 2303,3245
  (road city-loc-327 city-loc-214)
  (= (road-length city-loc-327 city-loc-214) 15)
  ; 2303,3245 -> 2163,3296
  (road city-loc-214 city-loc-327)
  (= (road-length city-loc-214 city-loc-327) 15)
  ; 1330,2251 -> 1210,2261
  (road city-loc-328 city-loc-61)
  (= (road-length city-loc-328 city-loc-61) 12)
  ; 1210,2261 -> 1330,2251
  (road city-loc-61 city-loc-328)
  (= (road-length city-loc-61 city-loc-328) 12)
  ; 1330,2251 -> 1350,2421
  (road city-loc-328 city-loc-176)
  (= (road-length city-loc-328 city-loc-176) 18)
  ; 1350,2421 -> 1330,2251
  (road city-loc-176 city-loc-328)
  (= (road-length city-loc-176 city-loc-328) 18)
  ; 1330,2251 -> 1381,2155
  (road city-loc-328 city-loc-306)
  (= (road-length city-loc-328 city-loc-306) 11)
  ; 1381,2155 -> 1330,2251
  (road city-loc-306 city-loc-328)
  (= (road-length city-loc-306 city-loc-328) 11)
  ; 568,2383 -> 686,2226
  (road city-loc-329 city-loc-7)
  (= (road-length city-loc-329 city-loc-7) 20)
  ; 686,2226 -> 568,2383
  (road city-loc-7 city-loc-329)
  (= (road-length city-loc-7 city-loc-329) 20)
  ; 568,2383 -> 581,2496
  (road city-loc-329 city-loc-21)
  (= (road-length city-loc-329 city-loc-21) 12)
  ; 581,2496 -> 568,2383
  (road city-loc-21 city-loc-329)
  (= (road-length city-loc-21 city-loc-329) 12)
  ; 3133,1653 -> 3110,1509
  (road city-loc-330 city-loc-79)
  (= (road-length city-loc-330 city-loc-79) 15)
  ; 3110,1509 -> 3133,1653
  (road city-loc-79 city-loc-330)
  (= (road-length city-loc-79 city-loc-330) 15)
  ; 3133,1653 -> 2996,1709
  (road city-loc-330 city-loc-187)
  (= (road-length city-loc-330 city-loc-187) 15)
  ; 2996,1709 -> 3133,1653
  (road city-loc-187 city-loc-330)
  (= (road-length city-loc-187 city-loc-330) 15)
  ; 3133,1653 -> 3211,1783
  (road city-loc-330 city-loc-194)
  (= (road-length city-loc-330 city-loc-194) 16)
  ; 3211,1783 -> 3133,1653
  (road city-loc-194 city-loc-330)
  (= (road-length city-loc-194 city-loc-330) 16)
  ; 3133,1653 -> 3279,1631
  (road city-loc-330 city-loc-237)
  (= (road-length city-loc-330 city-loc-237) 15)
  ; 3279,1631 -> 3133,1653
  (road city-loc-237 city-loc-330)
  (= (road-length city-loc-237 city-loc-330) 15)
  ; 978,2309 -> 886,2237
  (road city-loc-331 city-loc-6)
  (= (road-length city-loc-331 city-loc-6) 12)
  ; 886,2237 -> 978,2309
  (road city-loc-6 city-loc-331)
  (= (road-length city-loc-6 city-loc-331) 12)
  ; 978,2309 -> 896,2393
  (road city-loc-331 city-loc-146)
  (= (road-length city-loc-331 city-loc-146) 12)
  ; 896,2393 -> 978,2309
  (road city-loc-146 city-loc-331)
  (= (road-length city-loc-146 city-loc-331) 12)
  ; 978,2309 -> 1098,2454
  (road city-loc-331 city-loc-215)
  (= (road-length city-loc-331 city-loc-215) 19)
  ; 1098,2454 -> 978,2309
  (road city-loc-215 city-loc-331)
  (= (road-length city-loc-215 city-loc-331) 19)
  ; 978,2309 -> 1101,2289
  (road city-loc-331 city-loc-284)
  (= (road-length city-loc-331 city-loc-284) 13)
  ; 1101,2289 -> 978,2309
  (road city-loc-284 city-loc-331)
  (= (road-length city-loc-284 city-loc-331) 13)
  ; 978,2309 -> 798,2329
  (road city-loc-331 city-loc-318)
  (= (road-length city-loc-331 city-loc-318) 19)
  ; 798,2329 -> 978,2309
  (road city-loc-318 city-loc-331)
  (= (road-length city-loc-318 city-loc-331) 19)
  ; 2000,3238 -> 1959,3356
  (road city-loc-332 city-loc-130)
  (= (road-length city-loc-332 city-loc-130) 13)
  ; 1959,3356 -> 2000,3238
  (road city-loc-130 city-loc-332)
  (= (road-length city-loc-130 city-loc-332) 13)
  ; 2000,3238 -> 1884,3162
  (road city-loc-332 city-loc-266)
  (= (road-length city-loc-332 city-loc-266) 14)
  ; 1884,3162 -> 2000,3238
  (road city-loc-266 city-loc-332)
  (= (road-length city-loc-266 city-loc-332) 14)
  ; 2000,3238 -> 2163,3296
  (road city-loc-332 city-loc-327)
  (= (road-length city-loc-332 city-loc-327) 18)
  ; 2163,3296 -> 2000,3238
  (road city-loc-327 city-loc-332)
  (= (road-length city-loc-327 city-loc-332) 18)
  ; 2850,3018 -> 3054,3019
  (road city-loc-333 city-loc-94)
  (= (road-length city-loc-333 city-loc-94) 21)
  ; 3054,3019 -> 2850,3018
  (road city-loc-94 city-loc-333)
  (= (road-length city-loc-94 city-loc-333) 21)
  ; 2850,3018 -> 2891,3139
  (road city-loc-333 city-loc-111)
  (= (road-length city-loc-333 city-loc-111) 13)
  ; 2891,3139 -> 2850,3018
  (road city-loc-111 city-loc-333)
  (= (road-length city-loc-111 city-loc-333) 13)
  ; 2850,3018 -> 2831,2885
  (road city-loc-333 city-loc-219)
  (= (road-length city-loc-333 city-loc-219) 14)
  ; 2831,2885 -> 2850,3018
  (road city-loc-219 city-loc-333)
  (= (road-length city-loc-219 city-loc-333) 14)
  ; 839,1296 -> 818,1400
  (road city-loc-334 city-loc-154)
  (= (road-length city-loc-334 city-loc-154) 11)
  ; 818,1400 -> 839,1296
  (road city-loc-154 city-loc-334)
  (= (road-length city-loc-154 city-loc-334) 11)
  ; 839,1296 -> 967,1324
  (road city-loc-334 city-loc-213)
  (= (road-length city-loc-334 city-loc-213) 14)
  ; 967,1324 -> 839,1296
  (road city-loc-213 city-loc-334)
  (= (road-length city-loc-213 city-loc-334) 14)
  ; 2693,2937 -> 2831,2885
  (road city-loc-335 city-loc-219)
  (= (road-length city-loc-335 city-loc-219) 15)
  ; 2831,2885 -> 2693,2937
  (road city-loc-219 city-loc-335)
  (= (road-length city-loc-219 city-loc-335) 15)
  ; 2693,2937 -> 2850,3018
  (road city-loc-335 city-loc-333)
  (= (road-length city-loc-335 city-loc-333) 18)
  ; 2850,3018 -> 2693,2937
  (road city-loc-333 city-loc-335)
  (= (road-length city-loc-333 city-loc-335) 18)
  ; 2027,2949 -> 1920,3012
  (road city-loc-336 city-loc-66)
  (= (road-length city-loc-336 city-loc-66) 13)
  ; 1920,3012 -> 2027,2949
  (road city-loc-66 city-loc-336)
  (= (road-length city-loc-66 city-loc-336) 13)
  ; 2027,2949 -> 2157,3027
  (road city-loc-336 city-loc-224)
  (= (road-length city-loc-336 city-loc-224) 16)
  ; 2157,3027 -> 2027,2949
  (road city-loc-224 city-loc-336)
  (= (road-length city-loc-224 city-loc-336) 16)
  ; 2027,2949 -> 1926,2781
  (road city-loc-336 city-loc-272)
  (= (road-length city-loc-336 city-loc-272) 20)
  ; 1926,2781 -> 2027,2949
  (road city-loc-272 city-loc-336)
  (= (road-length city-loc-272 city-loc-336) 20)
  ; 949,2685 -> 886,2578
  (road city-loc-337 city-loc-68)
  (= (road-length city-loc-337 city-loc-68) 13)
  ; 886,2578 -> 949,2685
  (road city-loc-68 city-loc-337)
  (= (road-length city-loc-68 city-loc-337) 13)
  ; 949,2685 -> 999,2780
  (road city-loc-337 city-loc-239)
  (= (road-length city-loc-337 city-loc-239) 11)
  ; 999,2780 -> 949,2685
  (road city-loc-239 city-loc-337)
  (= (road-length city-loc-239 city-loc-337) 11)
  ; 949,2685 -> 1076,2557
  (road city-loc-337 city-loc-277)
  (= (road-length city-loc-337 city-loc-277) 18)
  ; 1076,2557 -> 949,2685
  (road city-loc-277 city-loc-337)
  (= (road-length city-loc-277 city-loc-337) 18)
  ; 949,2685 -> 1082,2718
  (road city-loc-337 city-loc-285)
  (= (road-length city-loc-337 city-loc-285) 14)
  ; 1082,2718 -> 949,2685
  (road city-loc-285 city-loc-337)
  (= (road-length city-loc-285 city-loc-337) 14)
  ; 3289,1167 -> 3098,1236
  (road city-loc-338 city-loc-103)
  (= (road-length city-loc-338 city-loc-103) 21)
  ; 3098,1236 -> 3289,1167
  (road city-loc-103 city-loc-338)
  (= (road-length city-loc-103 city-loc-338) 21)
  ; 3289,1167 -> 3350,1029
  (road city-loc-338 city-loc-179)
  (= (road-length city-loc-338 city-loc-179) 16)
  ; 3350,1029 -> 3289,1167
  (road city-loc-179 city-loc-338)
  (= (road-length city-loc-179 city-loc-338) 16)
  ; 3289,1167 -> 3373,1233
  (road city-loc-338 city-loc-261)
  (= (road-length city-loc-338 city-loc-261) 11)
  ; 3373,1233 -> 3289,1167
  (road city-loc-261 city-loc-338)
  (= (road-length city-loc-261 city-loc-338) 11)
  ; 2784,879 -> 2922,757
  (road city-loc-339 city-loc-87)
  (= (road-length city-loc-339 city-loc-87) 19)
  ; 2922,757 -> 2784,879
  (road city-loc-87 city-loc-339)
  (= (road-length city-loc-87 city-loc-339) 19)
  ; 2784,879 -> 2946,1011
  (road city-loc-339 city-loc-256)
  (= (road-length city-loc-339 city-loc-256) 21)
  ; 2946,1011 -> 2784,879
  (road city-loc-256 city-loc-339)
  (= (road-length city-loc-256 city-loc-339) 21)
  ; 2784,879 -> 2609,891
  (road city-loc-339 city-loc-299)
  (= (road-length city-loc-339 city-loc-299) 18)
  ; 2609,891 -> 2784,879
  (road city-loc-299 city-loc-339)
  (= (road-length city-loc-299 city-loc-339) 18)
  ; 3008,2825 -> 3054,3019
  (road city-loc-340 city-loc-94)
  (= (road-length city-loc-340 city-loc-94) 20)
  ; 3054,3019 -> 3008,2825
  (road city-loc-94 city-loc-340)
  (= (road-length city-loc-94 city-loc-340) 20)
  ; 3008,2825 -> 3200,2861
  (road city-loc-340 city-loc-148)
  (= (road-length city-loc-340 city-loc-148) 20)
  ; 3200,2861 -> 3008,2825
  (road city-loc-148 city-loc-340)
  (= (road-length city-loc-148 city-loc-340) 20)
  ; 3008,2825 -> 2831,2885
  (road city-loc-340 city-loc-219)
  (= (road-length city-loc-340 city-loc-219) 19)
  ; 2831,2885 -> 3008,2825
  (road city-loc-219 city-loc-340)
  (= (road-length city-loc-219 city-loc-340) 19)
  ; 3008,2825 -> 3012,2664
  (road city-loc-340 city-loc-260)
  (= (road-length city-loc-340 city-loc-260) 17)
  ; 3012,2664 -> 3008,2825
  (road city-loc-260 city-loc-340)
  (= (road-length city-loc-260 city-loc-340) 17)
  ; 3008,2825 -> 3100,2727
  (road city-loc-340 city-loc-325)
  (= (road-length city-loc-340 city-loc-325) 14)
  ; 3100,2727 -> 3008,2825
  (road city-loc-325 city-loc-340)
  (= (road-length city-loc-325 city-loc-340) 14)
  ; 1584,3360 -> 1664,3263
  (road city-loc-341 city-loc-22)
  (= (road-length city-loc-341 city-loc-22) 13)
  ; 1664,3263 -> 1584,3360
  (road city-loc-22 city-loc-341)
  (= (road-length city-loc-22 city-loc-341) 13)
  ; 3005,873 -> 3104,826
  (road city-loc-342 city-loc-65)
  (= (road-length city-loc-342 city-loc-65) 11)
  ; 3104,826 -> 3005,873
  (road city-loc-65 city-loc-342)
  (= (road-length city-loc-65 city-loc-342) 11)
  ; 3005,873 -> 2922,757
  (road city-loc-342 city-loc-87)
  (= (road-length city-loc-342 city-loc-87) 15)
  ; 2922,757 -> 3005,873
  (road city-loc-87 city-loc-342)
  (= (road-length city-loc-87 city-loc-342) 15)
  ; 3005,873 -> 3067,1001
  (road city-loc-342 city-loc-105)
  (= (road-length city-loc-342 city-loc-105) 15)
  ; 3067,1001 -> 3005,873
  (road city-loc-105 city-loc-342)
  (= (road-length city-loc-105 city-loc-342) 15)
  ; 3005,873 -> 2946,1011
  (road city-loc-342 city-loc-256)
  (= (road-length city-loc-342 city-loc-256) 15)
  ; 2946,1011 -> 3005,873
  (road city-loc-256 city-loc-342)
  (= (road-length city-loc-256 city-loc-342) 15)
  ; 2317,3352 -> 2303,3245
  (road city-loc-343 city-loc-214)
  (= (road-length city-loc-343 city-loc-214) 11)
  ; 2303,3245 -> 2317,3352
  (road city-loc-214 city-loc-343)
  (= (road-length city-loc-214 city-loc-343) 11)
  ; 2317,3352 -> 2163,3296
  (road city-loc-343 city-loc-327)
  (= (road-length city-loc-343 city-loc-327) 17)
  ; 2163,3296 -> 2317,3352
  (road city-loc-327 city-loc-343)
  (= (road-length city-loc-327 city-loc-343) 17)
  ; 1840,456 -> 1760,360
  (road city-loc-344 city-loc-90)
  (= (road-length city-loc-344 city-loc-90) 13)
  ; 1760,360 -> 1840,456
  (road city-loc-90 city-loc-344)
  (= (road-length city-loc-90 city-loc-344) 13)
  ; 1840,456 -> 1847,665
  (road city-loc-344 city-loc-124)
  (= (road-length city-loc-344 city-loc-124) 21)
  ; 1847,665 -> 1840,456
  (road city-loc-124 city-loc-344)
  (= (road-length city-loc-124 city-loc-344) 21)
  ; 1840,456 -> 1737,460
  (road city-loc-344 city-loc-135)
  (= (road-length city-loc-344 city-loc-135) 11)
  ; 1737,460 -> 1840,456
  (road city-loc-135 city-loc-344)
  (= (road-length city-loc-135 city-loc-344) 11)
  ; 27,1883 -> 193,1759
  (road city-loc-345 city-loc-56)
  (= (road-length city-loc-345 city-loc-56) 21)
  ; 193,1759 -> 27,1883
  (road city-loc-56 city-loc-345)
  (= (road-length city-loc-56 city-loc-345) 21)
  ; 27,1883 -> 41,2011
  (road city-loc-345 city-loc-212)
  (= (road-length city-loc-345 city-loc-212) 13)
  ; 41,2011 -> 27,1883
  (road city-loc-212 city-loc-345)
  (= (road-length city-loc-212 city-loc-345) 13)
  ; 27,1883 -> 216,1857
  (road city-loc-345 city-loc-268)
  (= (road-length city-loc-345 city-loc-268) 20)
  ; 216,1857 -> 27,1883
  (road city-loc-268 city-loc-345)
  (= (road-length city-loc-268 city-loc-345) 20)
  ; 1854,256 -> 1733,223
  (road city-loc-346 city-loc-47)
  (= (road-length city-loc-346 city-loc-47) 13)
  ; 1733,223 -> 1854,256
  (road city-loc-47 city-loc-346)
  (= (road-length city-loc-47 city-loc-346) 13)
  ; 1854,256 -> 1760,360
  (road city-loc-346 city-loc-90)
  (= (road-length city-loc-346 city-loc-90) 14)
  ; 1760,360 -> 1854,256
  (road city-loc-90 city-loc-346)
  (= (road-length city-loc-90 city-loc-346) 14)
  ; 1854,256 -> 1777,72
  (road city-loc-346 city-loc-97)
  (= (road-length city-loc-346 city-loc-97) 20)
  ; 1777,72 -> 1854,256
  (road city-loc-97 city-loc-346)
  (= (road-length city-loc-97 city-loc-346) 20)
  ; 1854,256 -> 2008,278
  (road city-loc-346 city-loc-310)
  (= (road-length city-loc-346 city-loc-310) 16)
  ; 2008,278 -> 1854,256
  (road city-loc-310 city-loc-346)
  (= (road-length city-loc-310 city-loc-346) 16)
  ; 1854,256 -> 1840,456
  (road city-loc-346 city-loc-344)
  (= (road-length city-loc-346 city-loc-344) 20)
  ; 1840,456 -> 1854,256
  (road city-loc-344 city-loc-346)
  (= (road-length city-loc-344 city-loc-346) 20)
  ; 1025,1110 -> 1161,1157
  (road city-loc-347 city-loc-175)
  (= (road-length city-loc-347 city-loc-175) 15)
  ; 1161,1157 -> 1025,1110
  (road city-loc-175 city-loc-347)
  (= (road-length city-loc-175 city-loc-347) 15)
  ; 1025,1110 -> 920,964
  (road city-loc-347 city-loc-308)
  (= (road-length city-loc-347 city-loc-308) 18)
  ; 920,964 -> 1025,1110
  (road city-loc-308 city-loc-347)
  (= (road-length city-loc-308 city-loc-347) 18)
  ; 1987,828 -> 2118,927
  (road city-loc-348 city-loc-238)
  (= (road-length city-loc-348 city-loc-238) 17)
  ; 2118,927 -> 1987,828
  (road city-loc-238 city-loc-348)
  (= (road-length city-loc-238 city-loc-348) 17)
  ; 1987,828 -> 1901,973
  (road city-loc-348 city-loc-258)
  (= (road-length city-loc-348 city-loc-258) 17)
  ; 1901,973 -> 1987,828
  (road city-loc-258 city-loc-348)
  (= (road-length city-loc-258 city-loc-348) 17)
  ; 1626,2671 -> 1699,2759
  (road city-loc-349 city-loc-88)
  (= (road-length city-loc-349 city-loc-88) 12)
  ; 1699,2759 -> 1626,2671
  (road city-loc-88 city-loc-349)
  (= (road-length city-loc-88 city-loc-349) 12)
  ; 1626,2671 -> 1559,2473
  (road city-loc-349 city-loc-100)
  (= (road-length city-loc-349 city-loc-100) 21)
  ; 1559,2473 -> 1626,2671
  (road city-loc-100 city-loc-349)
  (= (road-length city-loc-100 city-loc-349) 21)
  ; 905,478 -> 778,580
  (road city-loc-350 city-loc-19)
  (= (road-length city-loc-350 city-loc-19) 17)
  ; 778,580 -> 905,478
  (road city-loc-19 city-loc-350)
  (= (road-length city-loc-19 city-loc-350) 17)
  ; 905,478 -> 766,460
  (road city-loc-350 city-loc-203)
  (= (road-length city-loc-350 city-loc-203) 14)
  ; 766,460 -> 905,478
  (road city-loc-203 city-loc-350)
  (= (road-length city-loc-203 city-loc-350) 14)
  ; 905,478 -> 993,568
  (road city-loc-350 city-loc-231)
  (= (road-length city-loc-350 city-loc-231) 13)
  ; 993,568 -> 905,478
  (road city-loc-231 city-loc-350)
  (= (road-length city-loc-231 city-loc-350) 13)
  ; 931,1641 -> 994,1524
  (road city-loc-351 city-loc-84)
  (= (road-length city-loc-351 city-loc-84) 14)
  ; 994,1524 -> 931,1641
  (road city-loc-84 city-loc-351)
  (= (road-length city-loc-84 city-loc-351) 14)
  ; 931,1641 -> 741,1691
  (road city-loc-351 city-loc-222)
  (= (road-length city-loc-351 city-loc-222) 20)
  ; 741,1691 -> 931,1641
  (road city-loc-222 city-loc-351)
  (= (road-length city-loc-222 city-loc-351) 20)
  ; 3006,3152 -> 3054,3019
  (road city-loc-352 city-loc-94)
  (= (road-length city-loc-352 city-loc-94) 15)
  ; 3054,3019 -> 3006,3152
  (road city-loc-94 city-loc-352)
  (= (road-length city-loc-94 city-loc-352) 15)
  ; 3006,3152 -> 2891,3139
  (road city-loc-352 city-loc-111)
  (= (road-length city-loc-352 city-loc-111) 12)
  ; 2891,3139 -> 3006,3152
  (road city-loc-111 city-loc-352)
  (= (road-length city-loc-111 city-loc-352) 12)
  ; 3006,3152 -> 3078,3309
  (road city-loc-352 city-loc-302)
  (= (road-length city-loc-352 city-loc-302) 18)
  ; 3078,3309 -> 3006,3152
  (road city-loc-302 city-loc-352)
  (= (road-length city-loc-302 city-loc-352) 18)
  ; 3006,3152 -> 2850,3018
  (road city-loc-352 city-loc-333)
  (= (road-length city-loc-352 city-loc-333) 21)
  ; 2850,3018 -> 3006,3152
  (road city-loc-333 city-loc-352)
  (= (road-length city-loc-333 city-loc-352) 21)
  ; 2718,3091 -> 2708,3213
  (road city-loc-353 city-loc-43)
  (= (road-length city-loc-353 city-loc-43) 13)
  ; 2708,3213 -> 2718,3091
  (road city-loc-43 city-loc-353)
  (= (road-length city-loc-43 city-loc-353) 13)
  ; 2718,3091 -> 2891,3139
  (road city-loc-353 city-loc-111)
  (= (road-length city-loc-353 city-loc-111) 18)
  ; 2891,3139 -> 2718,3091
  (road city-loc-111 city-loc-353)
  (= (road-length city-loc-111 city-loc-353) 18)
  ; 2718,3091 -> 2584,3219
  (road city-loc-353 city-loc-116)
  (= (road-length city-loc-353 city-loc-116) 19)
  ; 2584,3219 -> 2718,3091
  (road city-loc-116 city-loc-353)
  (= (road-length city-loc-116 city-loc-353) 19)
  ; 2718,3091 -> 2850,3018
  (road city-loc-353 city-loc-333)
  (= (road-length city-loc-353 city-loc-333) 16)
  ; 2850,3018 -> 2718,3091
  (road city-loc-333 city-loc-353)
  (= (road-length city-loc-333 city-loc-353) 16)
  ; 2718,3091 -> 2693,2937
  (road city-loc-353 city-loc-335)
  (= (road-length city-loc-353 city-loc-335) 16)
  ; 2693,2937 -> 2718,3091
  (road city-loc-335 city-loc-353)
  (= (road-length city-loc-335 city-loc-353) 16)
  ; 523,883 -> 555,1032
  (road city-loc-354 city-loc-34)
  (= (road-length city-loc-354 city-loc-34) 16)
  ; 555,1032 -> 523,883
  (road city-loc-34 city-loc-354)
  (= (road-length city-loc-34 city-loc-354) 16)
  ; 523,883 -> 385,807
  (road city-loc-354 city-loc-64)
  (= (road-length city-loc-354 city-loc-64) 16)
  ; 385,807 -> 523,883
  (road city-loc-64 city-loc-354)
  (= (road-length city-loc-64 city-loc-354) 16)
  ; 523,883 -> 552,718
  (road city-loc-354 city-loc-191)
  (= (road-length city-loc-354 city-loc-191) 17)
  ; 552,718 -> 523,883
  (road city-loc-191 city-loc-354)
  (= (road-length city-loc-191 city-loc-354) 17)
  ; 523,883 -> 422,964
  (road city-loc-354 city-loc-209)
  (= (road-length city-loc-354 city-loc-209) 13)
  ; 422,964 -> 523,883
  (road city-loc-209 city-loc-354)
  (= (road-length city-loc-209 city-loc-354) 13)
  ; 904,1195 -> 744,1098
  (road city-loc-355 city-loc-71)
  (= (road-length city-loc-355 city-loc-71) 19)
  ; 744,1098 -> 904,1195
  (road city-loc-71 city-loc-355)
  (= (road-length city-loc-71 city-loc-355) 19)
  ; 904,1195 -> 967,1324
  (road city-loc-355 city-loc-213)
  (= (road-length city-loc-355 city-loc-213) 15)
  ; 967,1324 -> 904,1195
  (road city-loc-213 city-loc-355)
  (= (road-length city-loc-213 city-loc-355) 15)
  ; 904,1195 -> 839,1296
  (road city-loc-355 city-loc-334)
  (= (road-length city-loc-355 city-loc-334) 12)
  ; 839,1296 -> 904,1195
  (road city-loc-334 city-loc-355)
  (= (road-length city-loc-334 city-loc-355) 12)
  ; 904,1195 -> 1025,1110
  (road city-loc-355 city-loc-347)
  (= (road-length city-loc-355 city-loc-347) 15)
  ; 1025,1110 -> 904,1195
  (road city-loc-347 city-loc-355)
  (= (road-length city-loc-347 city-loc-355) 15)
  ; 668,2068 -> 686,2226
  (road city-loc-356 city-loc-7)
  (= (road-length city-loc-356 city-loc-7) 16)
  ; 686,2226 -> 668,2068
  (road city-loc-7 city-loc-356)
  (= (road-length city-loc-7 city-loc-356) 16)
  ; 668,2068 -> 491,2138
  (road city-loc-356 city-loc-145)
  (= (road-length city-loc-356 city-loc-145) 19)
  ; 491,2138 -> 668,2068
  (road city-loc-145 city-loc-356)
  (= (road-length city-loc-145 city-loc-356) 19)
  ; 668,2068 -> 604,1937
  (road city-loc-356 city-loc-211)
  (= (road-length city-loc-356 city-loc-211) 15)
  ; 604,1937 -> 668,2068
  (road city-loc-211 city-loc-356)
  (= (road-length city-loc-211 city-loc-356) 15)
  ; 668,2068 -> 567,2073
  (road city-loc-356 city-loc-320)
  (= (road-length city-loc-356 city-loc-320) 11)
  ; 567,2073 -> 668,2068
  (road city-loc-320 city-loc-356)
  (= (road-length city-loc-320 city-loc-356) 11)
  ; 1522,553 -> 1318,534
  (road city-loc-357 city-loc-27)
  (= (road-length city-loc-357 city-loc-27) 21)
  ; 1318,534 -> 1522,553
  (road city-loc-27 city-loc-357)
  (= (road-length city-loc-27 city-loc-357) 21)
  ; 1522,553 -> 1423,526
  (road city-loc-357 city-loc-36)
  (= (road-length city-loc-357 city-loc-36) 11)
  ; 1423,526 -> 1522,553
  (road city-loc-36 city-loc-357)
  (= (road-length city-loc-36 city-loc-357) 11)
  ; 1522,553 -> 1631,733
  (road city-loc-357 city-loc-58)
  (= (road-length city-loc-357 city-loc-58) 21)
  ; 1631,733 -> 1522,553
  (road city-loc-58 city-loc-357)
  (= (road-length city-loc-58 city-loc-357) 21)
  ; 1522,553 -> 1530,746
  (road city-loc-357 city-loc-60)
  (= (road-length city-loc-357 city-loc-60) 20)
  ; 1530,746 -> 1522,553
  (road city-loc-60 city-loc-357)
  (= (road-length city-loc-60 city-loc-357) 20)
  ; 1522,553 -> 1629,500
  (road city-loc-357 city-loc-63)
  (= (road-length city-loc-357 city-loc-63) 12)
  ; 1629,500 -> 1522,553
  (road city-loc-63 city-loc-357)
  (= (road-length city-loc-63 city-loc-357) 12)
  ; 1522,553 -> 1664,600
  (road city-loc-357 city-loc-70)
  (= (road-length city-loc-357 city-loc-70) 15)
  ; 1664,600 -> 1522,553
  (road city-loc-70 city-loc-357)
  (= (road-length city-loc-70 city-loc-357) 15)
  ; 194,1591 -> 9,1535
  (road city-loc-358 city-loc-16)
  (= (road-length city-loc-358 city-loc-16) 20)
  ; 9,1535 -> 194,1591
  (road city-loc-16 city-loc-358)
  (= (road-length city-loc-16 city-loc-358) 20)
  ; 194,1591 -> 326,1592
  (road city-loc-358 city-loc-32)
  (= (road-length city-loc-358 city-loc-32) 14)
  ; 326,1592 -> 194,1591
  (road city-loc-32 city-loc-358)
  (= (road-length city-loc-32 city-loc-358) 14)
  ; 194,1591 -> 193,1759
  (road city-loc-358 city-loc-56)
  (= (road-length city-loc-358 city-loc-56) 17)
  ; 193,1759 -> 194,1591
  (road city-loc-56 city-loc-358)
  (= (road-length city-loc-56 city-loc-358) 17)
  ; 194,1591 -> 85,1433
  (road city-loc-358 city-loc-139)
  (= (road-length city-loc-358 city-loc-139) 20)
  ; 85,1433 -> 194,1591
  (road city-loc-139 city-loc-358)
  (= (road-length city-loc-139 city-loc-358) 20)
  ; 1923,2479 -> 1912,2348
  (road city-loc-359 city-loc-44)
  (= (road-length city-loc-359 city-loc-44) 14)
  ; 1912,2348 -> 1923,2479
  (road city-loc-44 city-loc-359)
  (= (road-length city-loc-44 city-loc-359) 14)
  ; 1923,2479 -> 1830,2599
  (road city-loc-359 city-loc-114)
  (= (road-length city-loc-359 city-loc-114) 16)
  ; 1830,2599 -> 1923,2479
  (road city-loc-114 city-loc-359)
  (= (road-length city-loc-114 city-loc-359) 16)
  ; 2743,1016 -> 2743,1172
  (road city-loc-360 city-loc-177)
  (= (road-length city-loc-360 city-loc-177) 16)
  ; 2743,1172 -> 2743,1016
  (road city-loc-177 city-loc-360)
  (= (road-length city-loc-177 city-loc-360) 16)
  ; 2743,1016 -> 2946,1011
  (road city-loc-360 city-loc-256)
  (= (road-length city-loc-360 city-loc-256) 21)
  ; 2946,1011 -> 2743,1016
  (road city-loc-256 city-loc-360)
  (= (road-length city-loc-256 city-loc-360) 21)
  ; 2743,1016 -> 2609,891
  (road city-loc-360 city-loc-299)
  (= (road-length city-loc-360 city-loc-299) 19)
  ; 2609,891 -> 2743,1016
  (road city-loc-299 city-loc-360)
  (= (road-length city-loc-299 city-loc-360) 19)
  ; 2743,1016 -> 2784,879
  (road city-loc-360 city-loc-339)
  (= (road-length city-loc-360 city-loc-339) 15)
  ; 2784,879 -> 2743,1016
  (road city-loc-339 city-loc-360)
  (= (road-length city-loc-339 city-loc-360) 15)
  ; 1216,2642 -> 1270,2538
  (road city-loc-361 city-loc-236)
  (= (road-length city-loc-361 city-loc-236) 12)
  ; 1270,2538 -> 1216,2642
  (road city-loc-236 city-loc-361)
  (= (road-length city-loc-236 city-loc-361) 12)
  ; 1216,2642 -> 1076,2557
  (road city-loc-361 city-loc-277)
  (= (road-length city-loc-361 city-loc-277) 17)
  ; 1076,2557 -> 1216,2642
  (road city-loc-277 city-loc-361)
  (= (road-length city-loc-277 city-loc-361) 17)
  ; 1216,2642 -> 1082,2718
  (road city-loc-361 city-loc-285)
  (= (road-length city-loc-361 city-loc-285) 16)
  ; 1082,2718 -> 1216,2642
  (road city-loc-285 city-loc-361)
  (= (road-length city-loc-285 city-loc-361) 16)
  ; 2321,1509 -> 2532,1514
  (road city-loc-362 city-loc-26)
  (= (road-length city-loc-362 city-loc-26) 22)
  ; 2532,1514 -> 2321,1509
  (road city-loc-26 city-loc-362)
  (= (road-length city-loc-26 city-loc-362) 22)
  ; 2321,1509 -> 2333,1317
  (road city-loc-362 city-loc-45)
  (= (road-length city-loc-362 city-loc-45) 20)
  ; 2333,1317 -> 2321,1509
  (road city-loc-45 city-loc-362)
  (= (road-length city-loc-45 city-loc-362) 20)
  ; 2321,1509 -> 2234,1383
  (road city-loc-362 city-loc-170)
  (= (road-length city-loc-362 city-loc-170) 16)
  ; 2234,1383 -> 2321,1509
  (road city-loc-170 city-loc-362)
  (= (road-length city-loc-170 city-loc-362) 16)
  ; 1469,1581 -> 1367,1503
  (road city-loc-363 city-loc-227)
  (= (road-length city-loc-363 city-loc-227) 13)
  ; 1367,1503 -> 1469,1581
  (road city-loc-227 city-loc-363)
  (= (road-length city-loc-227 city-loc-363) 13)
  ; 1469,1581 -> 1542,1663
  (road city-loc-363 city-loc-234)
  (= (road-length city-loc-363 city-loc-234) 11)
  ; 1542,1663 -> 1469,1581
  (road city-loc-234 city-loc-363)
  (= (road-length city-loc-234 city-loc-363) 11)
  ; 2508,3136 -> 2402,2988
  (road city-loc-364 city-loc-50)
  (= (road-length city-loc-364 city-loc-50) 19)
  ; 2402,2988 -> 2508,3136
  (road city-loc-50 city-loc-364)
  (= (road-length city-loc-50 city-loc-364) 19)
  ; 2508,3136 -> 2584,3219
  (road city-loc-364 city-loc-116)
  (= (road-length city-loc-364 city-loc-116) 12)
  ; 2584,3219 -> 2508,3136
  (road city-loc-116 city-loc-364)
  (= (road-length city-loc-116 city-loc-364) 12)
  ; 2508,3136 -> 2319,3044
  (road city-loc-364 city-loc-117)
  (= (road-length city-loc-364 city-loc-117) 21)
  ; 2319,3044 -> 2508,3136
  (road city-loc-117 city-loc-364)
  (= (road-length city-loc-117 city-loc-364) 21)
  ; 2069,2555 -> 2247,2473
  (road city-loc-365 city-loc-129)
  (= (road-length city-loc-365 city-loc-129) 20)
  ; 2247,2473 -> 2069,2555
  (road city-loc-129 city-loc-365)
  (= (road-length city-loc-129 city-loc-365) 20)
  ; 2069,2555 -> 2175,2580
  (road city-loc-365 city-loc-245)
  (= (road-length city-loc-365 city-loc-245) 11)
  ; 2175,2580 -> 2069,2555
  (road city-loc-245 city-loc-365)
  (= (road-length city-loc-245 city-loc-365) 11)
  ; 2069,2555 -> 2073,2684
  (road city-loc-365 city-loc-267)
  (= (road-length city-loc-365 city-loc-267) 13)
  ; 2073,2684 -> 2069,2555
  (road city-loc-267 city-loc-365)
  (= (road-length city-loc-267 city-loc-365) 13)
  ; 2069,2555 -> 1923,2479
  (road city-loc-365 city-loc-359)
  (= (road-length city-loc-365 city-loc-359) 17)
  ; 1923,2479 -> 2069,2555
  (road city-loc-359 city-loc-365)
  (= (road-length city-loc-359 city-loc-365) 17)
  ; 962,289 -> 864,139
  (road city-loc-366 city-loc-269)
  (= (road-length city-loc-366 city-loc-269) 18)
  ; 864,139 -> 962,289
  (road city-loc-269 city-loc-366)
  (= (road-length city-loc-269 city-loc-366) 18)
  ; 962,289 -> 1143,352
  (road city-loc-366 city-loc-303)
  (= (road-length city-loc-366 city-loc-303) 20)
  ; 1143,352 -> 962,289
  (road city-loc-303 city-loc-366)
  (= (road-length city-loc-303 city-loc-366) 20)
  ; 962,289 -> 1066,227
  (road city-loc-366 city-loc-314)
  (= (road-length city-loc-366 city-loc-314) 13)
  ; 1066,227 -> 962,289
  (road city-loc-314 city-loc-366)
  (= (road-length city-loc-314 city-loc-366) 13)
  ; 962,289 -> 905,478
  (road city-loc-366 city-loc-350)
  (= (road-length city-loc-366 city-loc-350) 20)
  ; 905,478 -> 962,289
  (road city-loc-350 city-loc-366)
  (= (road-length city-loc-350 city-loc-366) 20)
  ; 992,3082 -> 857,3093
  (road city-loc-367 city-loc-37)
  (= (road-length city-loc-367 city-loc-37) 14)
  ; 857,3093 -> 992,3082
  (road city-loc-37 city-loc-367)
  (= (road-length city-loc-37 city-loc-367) 14)
  ; 992,3082 -> 885,3252
  (road city-loc-367 city-loc-42)
  (= (road-length city-loc-367 city-loc-42) 21)
  ; 885,3252 -> 992,3082
  (road city-loc-42 city-loc-367)
  (= (road-length city-loc-42 city-loc-367) 21)
  ; 992,3082 -> 1151,2986
  (road city-loc-367 city-loc-225)
  (= (road-length city-loc-367 city-loc-225) 19)
  ; 1151,2986 -> 992,3082
  (road city-loc-225 city-loc-367)
  (= (road-length city-loc-225 city-loc-367) 19)
  ; 992,3082 -> 935,2932
  (road city-loc-367 city-loc-292)
  (= (road-length city-loc-367 city-loc-292) 16)
  ; 935,2932 -> 992,3082
  (road city-loc-292 city-loc-367)
  (= (road-length city-loc-292 city-loc-367) 16)
  ; 1934,1346 -> 2012,1451
  (road city-loc-368 city-loc-93)
  (= (road-length city-loc-368 city-loc-93) 14)
  ; 2012,1451 -> 1934,1346
  (road city-loc-93 city-loc-368)
  (= (road-length city-loc-93 city-loc-368) 14)
  ; 1934,1346 -> 2118,1241
  (road city-loc-368 city-loc-297)
  (= (road-length city-loc-368 city-loc-297) 22)
  ; 2118,1241 -> 1934,1346
  (road city-loc-297 city-loc-368)
  (= (road-length city-loc-297 city-loc-368) 22)
  ; 1934,1346 -> 2131,1375
  (road city-loc-368 city-loc-300)
  (= (road-length city-loc-368 city-loc-300) 20)
  ; 2131,1375 -> 1934,1346
  (road city-loc-300 city-loc-368)
  (= (road-length city-loc-300 city-loc-368) 20)
  ; 1934,1346 -> 1852,1421
  (road city-loc-368 city-loc-322)
  (= (road-length city-loc-368 city-loc-322) 12)
  ; 1852,1421 -> 1934,1346
  (road city-loc-322 city-loc-368)
  (= (road-length city-loc-322 city-loc-368) 12)
  ; 2583,2113 -> 2589,1995
  (road city-loc-369 city-loc-190)
  (= (road-length city-loc-369 city-loc-190) 12)
  ; 2589,1995 -> 2583,2113
  (road city-loc-190 city-loc-369)
  (= (road-length city-loc-190 city-loc-369) 12)
  ; 2583,2113 -> 2458,2168
  (road city-loc-369 city-loc-195)
  (= (road-length city-loc-369 city-loc-195) 14)
  ; 2458,2168 -> 2583,2113
  (road city-loc-195 city-loc-369)
  (= (road-length city-loc-195 city-loc-369) 14)
  ; 2583,2113 -> 2698,2159
  (road city-loc-369 city-loc-235)
  (= (road-length city-loc-369 city-loc-235) 13)
  ; 2698,2159 -> 2583,2113
  (road city-loc-235 city-loc-369)
  (= (road-length city-loc-235 city-loc-369) 13)
  ; 1241,3355 -> 1388,3247
  (road city-loc-370 city-loc-95)
  (= (road-length city-loc-370 city-loc-95) 19)
  ; 1388,3247 -> 1241,3355
  (road city-loc-95 city-loc-370)
  (= (road-length city-loc-95 city-loc-370) 19)
  ; 1241,3355 -> 1051,3297
  (road city-loc-370 city-loc-102)
  (= (road-length city-loc-370 city-loc-102) 20)
  ; 1051,3297 -> 1241,3355
  (road city-loc-102 city-loc-370)
  (= (road-length city-loc-102 city-loc-370) 20)
  ; 802,2708 -> 636,2827
  (road city-loc-371 city-loc-5)
  (= (road-length city-loc-371 city-loc-5) 21)
  ; 636,2827 -> 802,2708
  (road city-loc-5 city-loc-371)
  (= (road-length city-loc-5 city-loc-371) 21)
  ; 802,2708 -> 886,2578
  (road city-loc-371 city-loc-68)
  (= (road-length city-loc-371 city-loc-68) 16)
  ; 886,2578 -> 802,2708
  (road city-loc-68 city-loc-371)
  (= (road-length city-loc-68 city-loc-371) 16)
  ; 802,2708 -> 660,2700
  (road city-loc-371 city-loc-160)
  (= (road-length city-loc-371 city-loc-160) 15)
  ; 660,2700 -> 802,2708
  (road city-loc-160 city-loc-371)
  (= (road-length city-loc-160 city-loc-371) 15)
  ; 802,2708 -> 739,2514
  (road city-loc-371 city-loc-232)
  (= (road-length city-loc-371 city-loc-232) 21)
  ; 739,2514 -> 802,2708
  (road city-loc-232 city-loc-371)
  (= (road-length city-loc-232 city-loc-371) 21)
  ; 802,2708 -> 999,2780
  (road city-loc-371 city-loc-239)
  (= (road-length city-loc-371 city-loc-239) 21)
  ; 999,2780 -> 802,2708
  (road city-loc-239 city-loc-371)
  (= (road-length city-loc-239 city-loc-371) 21)
  ; 802,2708 -> 949,2685
  (road city-loc-371 city-loc-337)
  (= (road-length city-loc-371 city-loc-337) 15)
  ; 949,2685 -> 802,2708
  (road city-loc-337 city-loc-371)
  (= (road-length city-loc-337 city-loc-371) 15)
  ; 1452,1059 -> 1363,973
  (road city-loc-372 city-loc-207)
  (= (road-length city-loc-372 city-loc-207) 13)
  ; 1363,973 -> 1452,1059
  (road city-loc-207 city-loc-372)
  (= (road-length city-loc-207 city-loc-372) 13)
  ; 1452,1059 -> 1464,1177
  (road city-loc-372 city-loc-259)
  (= (road-length city-loc-372 city-loc-259) 12)
  ; 1464,1177 -> 1452,1059
  (road city-loc-259 city-loc-372)
  (= (road-length city-loc-259 city-loc-372) 12)
  ; 1452,1059 -> 1348,1179
  (road city-loc-372 city-loc-296)
  (= (road-length city-loc-372 city-loc-296) 16)
  ; 1348,1179 -> 1452,1059
  (road city-loc-296 city-loc-372)
  (= (road-length city-loc-296 city-loc-372) 16)
  ; 1455,1350 -> 1644,1351
  (road city-loc-373 city-loc-53)
  (= (road-length city-loc-373 city-loc-53) 19)
  ; 1644,1351 -> 1455,1350
  (road city-loc-53 city-loc-373)
  (= (road-length city-loc-53 city-loc-373) 19)
  ; 1455,1350 -> 1367,1503
  (road city-loc-373 city-loc-227)
  (= (road-length city-loc-373 city-loc-227) 18)
  ; 1367,1503 -> 1455,1350
  (road city-loc-227 city-loc-373)
  (= (road-length city-loc-227 city-loc-373) 18)
  ; 1455,1350 -> 1464,1177
  (road city-loc-373 city-loc-259)
  (= (road-length city-loc-373 city-loc-259) 18)
  ; 1464,1177 -> 1455,1350
  (road city-loc-259 city-loc-373)
  (= (road-length city-loc-259 city-loc-373) 18)
  ; 1455,1350 -> 1348,1179
  (road city-loc-373 city-loc-296)
  (= (road-length city-loc-373 city-loc-296) 21)
  ; 1348,1179 -> 1455,1350
  (road city-loc-296 city-loc-373)
  (= (road-length city-loc-296 city-loc-373) 21)
  ; 3208,3065 -> 3054,3019
  (road city-loc-374 city-loc-94)
  (= (road-length city-loc-374 city-loc-94) 17)
  ; 3054,3019 -> 3208,3065
  (road city-loc-94 city-loc-374)
  (= (road-length city-loc-94 city-loc-374) 17)
  ; 3208,3065 -> 3200,2861
  (road city-loc-374 city-loc-148)
  (= (road-length city-loc-374 city-loc-148) 21)
  ; 3200,2861 -> 3208,3065
  (road city-loc-148 city-loc-374)
  (= (road-length city-loc-148 city-loc-374) 21)
  ; 3208,3065 -> 3315,2977
  (road city-loc-374 city-loc-185)
  (= (road-length city-loc-374 city-loc-185) 14)
  ; 3315,2977 -> 3208,3065
  (road city-loc-185 city-loc-374)
  (= (road-length city-loc-185 city-loc-374) 14)
  ; 1120,1064 -> 1161,1157
  (road city-loc-375 city-loc-175)
  (= (road-length city-loc-375 city-loc-175) 11)
  ; 1161,1157 -> 1120,1064
  (road city-loc-175 city-loc-375)
  (= (road-length city-loc-175 city-loc-375) 11)
  ; 1120,1064 -> 1025,1110
  (road city-loc-375 city-loc-347)
  (= (road-length city-loc-375 city-loc-347) 11)
  ; 1025,1110 -> 1120,1064
  (road city-loc-347 city-loc-375)
  (= (road-length city-loc-347 city-loc-375) 11)
  ; 1821,1252 -> 1644,1351
  (road city-loc-376 city-loc-53)
  (= (road-length city-loc-376 city-loc-53) 21)
  ; 1644,1351 -> 1821,1252
  (road city-loc-53 city-loc-376)
  (= (road-length city-loc-53 city-loc-376) 21)
  ; 1821,1252 -> 1808,1122
  (road city-loc-376 city-loc-201)
  (= (road-length city-loc-376 city-loc-201) 14)
  ; 1808,1122 -> 1821,1252
  (road city-loc-201 city-loc-376)
  (= (road-length city-loc-201 city-loc-376) 14)
  ; 1821,1252 -> 1646,1234
  (road city-loc-376 city-loc-265)
  (= (road-length city-loc-376 city-loc-265) 18)
  ; 1646,1234 -> 1821,1252
  (road city-loc-265 city-loc-376)
  (= (road-length city-loc-265 city-loc-376) 18)
  ; 1821,1252 -> 1852,1421
  (road city-loc-376 city-loc-322)
  (= (road-length city-loc-376 city-loc-322) 18)
  ; 1852,1421 -> 1821,1252
  (road city-loc-322 city-loc-376)
  (= (road-length city-loc-322 city-loc-376) 18)
  ; 1821,1252 -> 1934,1346
  (road city-loc-376 city-loc-368)
  (= (road-length city-loc-376 city-loc-368) 15)
  ; 1934,1346 -> 1821,1252
  (road city-loc-368 city-loc-376)
  (= (road-length city-loc-368 city-loc-376) 15)
  ; 3232,1259 -> 3098,1236
  (road city-loc-377 city-loc-103)
  (= (road-length city-loc-377 city-loc-103) 14)
  ; 3098,1236 -> 3232,1259
  (road city-loc-103 city-loc-377)
  (= (road-length city-loc-103 city-loc-377) 14)
  ; 3232,1259 -> 3373,1233
  (road city-loc-377 city-loc-261)
  (= (road-length city-loc-377 city-loc-261) 15)
  ; 3373,1233 -> 3232,1259
  (road city-loc-261 city-loc-377)
  (= (road-length city-loc-261 city-loc-377) 15)
  ; 3232,1259 -> 3261,1378
  (road city-loc-377 city-loc-289)
  (= (road-length city-loc-377 city-loc-289) 13)
  ; 3261,1378 -> 3232,1259
  (road city-loc-289 city-loc-377)
  (= (road-length city-loc-289 city-loc-377) 13)
  ; 3232,1259 -> 3068,1134
  (road city-loc-377 city-loc-290)
  (= (road-length city-loc-377 city-loc-290) 21)
  ; 3068,1134 -> 3232,1259
  (road city-loc-290 city-loc-377)
  (= (road-length city-loc-290 city-loc-377) 21)
  ; 3232,1259 -> 3289,1167
  (road city-loc-377 city-loc-338)
  (= (road-length city-loc-377 city-loc-338) 11)
  ; 3289,1167 -> 3232,1259
  (road city-loc-338 city-loc-377)
  (= (road-length city-loc-338 city-loc-377) 11)
  ; 1419,2337 -> 1559,2473
  (road city-loc-378 city-loc-100)
  (= (road-length city-loc-378 city-loc-100) 20)
  ; 1559,2473 -> 1419,2337
  (road city-loc-100 city-loc-378)
  (= (road-length city-loc-100 city-loc-378) 20)
  ; 1419,2337 -> 1615,2312
  (road city-loc-378 city-loc-159)
  (= (road-length city-loc-378 city-loc-159) 20)
  ; 1615,2312 -> 1419,2337
  (road city-loc-159 city-loc-378)
  (= (road-length city-loc-159 city-loc-378) 20)
  ; 1419,2337 -> 1350,2421
  (road city-loc-378 city-loc-176)
  (= (road-length city-loc-378 city-loc-176) 11)
  ; 1350,2421 -> 1419,2337
  (road city-loc-176 city-loc-378)
  (= (road-length city-loc-176 city-loc-378) 11)
  ; 1419,2337 -> 1381,2155
  (road city-loc-378 city-loc-306)
  (= (road-length city-loc-378 city-loc-306) 19)
  ; 1381,2155 -> 1419,2337
  (road city-loc-306 city-loc-378)
  (= (road-length city-loc-306 city-loc-378) 19)
  ; 1419,2337 -> 1330,2251
  (road city-loc-378 city-loc-328)
  (= (road-length city-loc-378 city-loc-328) 13)
  ; 1330,2251 -> 1419,2337
  (road city-loc-328 city-loc-378)
  (= (road-length city-loc-328 city-loc-378) 13)
  ; 2126,1640 -> 2130,1798
  (road city-loc-379 city-loc-140)
  (= (road-length city-loc-379 city-loc-140) 16)
  ; 2130,1798 -> 2126,1640
  (road city-loc-140 city-loc-379)
  (= (road-length city-loc-140 city-loc-379) 16)
  ; 2126,1640 -> 2026,1587
  (road city-loc-379 city-loc-262)
  (= (road-length city-loc-379 city-loc-262) 12)
  ; 2026,1587 -> 2126,1640
  (road city-loc-262 city-loc-379)
  (= (road-length city-loc-262 city-loc-379) 12)
  ; 2126,1640 -> 2216,1726
  (road city-loc-379 city-loc-326)
  (= (road-length city-loc-379 city-loc-326) 13)
  ; 2216,1726 -> 2126,1640
  (road city-loc-326 city-loc-379)
  (= (road-length city-loc-326 city-loc-379) 13)
  ; 3254,982 -> 3067,1001
  (road city-loc-380 city-loc-105)
  (= (road-length city-loc-380 city-loc-105) 19)
  ; 3067,1001 -> 3254,982
  (road city-loc-105 city-loc-380)
  (= (road-length city-loc-105 city-loc-380) 19)
  ; 3254,982 -> 3350,1029
  (road city-loc-380 city-loc-179)
  (= (road-length city-loc-380 city-loc-179) 11)
  ; 3350,1029 -> 3254,982
  (road city-loc-179 city-loc-380)
  (= (road-length city-loc-179 city-loc-380) 11)
  ; 3254,982 -> 3317,872
  (road city-loc-380 city-loc-255)
  (= (road-length city-loc-380 city-loc-255) 13)
  ; 3317,872 -> 3254,982
  (road city-loc-255 city-loc-380)
  (= (road-length city-loc-255 city-loc-380) 13)
  ; 3254,982 -> 3289,1167
  (road city-loc-380 city-loc-338)
  (= (road-length city-loc-380 city-loc-338) 19)
  ; 3289,1167 -> 3254,982
  (road city-loc-338 city-loc-380)
  (= (road-length city-loc-338 city-loc-380) 19)
  ; 771,1989 -> 604,1937
  (road city-loc-381 city-loc-211)
  (= (road-length city-loc-381 city-loc-211) 18)
  ; 604,1937 -> 771,1989
  (road city-loc-211 city-loc-381)
  (= (road-length city-loc-211 city-loc-381) 18)
  ; 771,1989 -> 945,1978
  (road city-loc-381 city-loc-221)
  (= (road-length city-loc-381 city-loc-221) 18)
  ; 945,1978 -> 771,1989
  (road city-loc-221 city-loc-381)
  (= (road-length city-loc-221 city-loc-381) 18)
  ; 771,1989 -> 668,2068
  (road city-loc-381 city-loc-356)
  (= (road-length city-loc-381 city-loc-356) 13)
  ; 668,2068 -> 771,1989
  (road city-loc-356 city-loc-381)
  (= (road-length city-loc-356 city-loc-381) 13)
  ; 1711,3058 -> 1664,3263
  (road city-loc-382 city-loc-22)
  (= (road-length city-loc-382 city-loc-22) 21)
  ; 1664,3263 -> 1711,3058
  (road city-loc-22 city-loc-382)
  (= (road-length city-loc-22 city-loc-382) 21)
  ; 1711,3058 -> 1609,3027
  (road city-loc-382 city-loc-123)
  (= (road-length city-loc-382 city-loc-123) 11)
  ; 1609,3027 -> 1711,3058
  (road city-loc-123 city-loc-382)
  (= (road-length city-loc-123 city-loc-382) 11)
  ; 1711,3058 -> 1749,3189
  (road city-loc-382 city-loc-189)
  (= (road-length city-loc-382 city-loc-189) 14)
  ; 1749,3189 -> 1711,3058
  (road city-loc-189 city-loc-382)
  (= (road-length city-loc-189 city-loc-382) 14)
  ; 1711,3058 -> 1736,2883
  (road city-loc-382 city-loc-247)
  (= (road-length city-loc-382 city-loc-247) 18)
  ; 1736,2883 -> 1711,3058
  (road city-loc-247 city-loc-382)
  (= (road-length city-loc-247 city-loc-382) 18)
  ; 1711,3058 -> 1884,3162
  (road city-loc-382 city-loc-266)
  (= (road-length city-loc-382 city-loc-266) 21)
  ; 1884,3162 -> 1711,3058
  (road city-loc-266 city-loc-382)
  (= (road-length city-loc-266 city-loc-382) 21)
  ; 2325,1707 -> 2504,1623
  (road city-loc-383 city-loc-73)
  (= (road-length city-loc-383 city-loc-73) 20)
  ; 2504,1623 -> 2325,1707
  (road city-loc-73 city-loc-383)
  (= (road-length city-loc-73 city-loc-383) 20)
  ; 2325,1707 -> 2443,1786
  (road city-loc-383 city-loc-181)
  (= (road-length city-loc-383 city-loc-181) 15)
  ; 2443,1786 -> 2325,1707
  (road city-loc-181 city-loc-383)
  (= (road-length city-loc-181 city-loc-383) 15)
  ; 2325,1707 -> 2365,1872
  (road city-loc-383 city-loc-315)
  (= (road-length city-loc-383 city-loc-315) 17)
  ; 2365,1872 -> 2325,1707
  (road city-loc-315 city-loc-383)
  (= (road-length city-loc-315 city-loc-383) 17)
  ; 2325,1707 -> 2216,1726
  (road city-loc-383 city-loc-326)
  (= (road-length city-loc-383 city-loc-326) 12)
  ; 2216,1726 -> 2325,1707
  (road city-loc-326 city-loc-383)
  (= (road-length city-loc-326 city-loc-383) 12)
  ; 2325,1707 -> 2321,1509
  (road city-loc-383 city-loc-362)
  (= (road-length city-loc-383 city-loc-362) 20)
  ; 2321,1509 -> 2325,1707
  (road city-loc-362 city-loc-383)
  (= (road-length city-loc-362 city-loc-383) 20)
  ; 2325,1707 -> 2126,1640
  (road city-loc-383 city-loc-379)
  (= (road-length city-loc-383 city-loc-379) 21)
  ; 2126,1640 -> 2325,1707
  (road city-loc-379 city-loc-383)
  (= (road-length city-loc-379 city-loc-383) 21)
  ; 1816,2454 -> 1912,2348
  (road city-loc-384 city-loc-44)
  (= (road-length city-loc-384 city-loc-44) 15)
  ; 1912,2348 -> 1816,2454
  (road city-loc-44 city-loc-384)
  (= (road-length city-loc-44 city-loc-384) 15)
  ; 1816,2454 -> 1830,2599
  (road city-loc-384 city-loc-114)
  (= (road-length city-loc-384 city-loc-114) 15)
  ; 1830,2599 -> 1816,2454
  (road city-loc-114 city-loc-384)
  (= (road-length city-loc-114 city-loc-384) 15)
  ; 1816,2454 -> 1923,2479
  (road city-loc-384 city-loc-359)
  (= (road-length city-loc-384 city-loc-359) 11)
  ; 1923,2479 -> 1816,2454
  (road city-loc-359 city-loc-384)
  (= (road-length city-loc-359 city-loc-384) 11)
  ; 1945,402 -> 2012,584
  (road city-loc-385 city-loc-76)
  (= (road-length city-loc-385 city-loc-76) 20)
  ; 2012,584 -> 1945,402
  (road city-loc-76 city-loc-385)
  (= (road-length city-loc-76 city-loc-385) 20)
  ; 1945,402 -> 1760,360
  (road city-loc-385 city-loc-90)
  (= (road-length city-loc-385 city-loc-90) 19)
  ; 1760,360 -> 1945,402
  (road city-loc-90 city-loc-385)
  (= (road-length city-loc-90 city-loc-385) 19)
  ; 1945,402 -> 2123,450
  (road city-loc-385 city-loc-134)
  (= (road-length city-loc-385 city-loc-134) 19)
  ; 2123,450 -> 1945,402
  (road city-loc-134 city-loc-385)
  (= (road-length city-loc-134 city-loc-385) 19)
  ; 1945,402 -> 2008,278
  (road city-loc-385 city-loc-310)
  (= (road-length city-loc-385 city-loc-310) 14)
  ; 2008,278 -> 1945,402
  (road city-loc-310 city-loc-385)
  (= (road-length city-loc-310 city-loc-385) 14)
  ; 1945,402 -> 1840,456
  (road city-loc-385 city-loc-344)
  (= (road-length city-loc-385 city-loc-344) 12)
  ; 1840,456 -> 1945,402
  (road city-loc-344 city-loc-385)
  (= (road-length city-loc-344 city-loc-385) 12)
  ; 1945,402 -> 1854,256
  (road city-loc-385 city-loc-346)
  (= (road-length city-loc-385 city-loc-346) 18)
  ; 1854,256 -> 1945,402
  (road city-loc-346 city-loc-385)
  (= (road-length city-loc-346 city-loc-385) 18)
  ; 717,3044 -> 683,2926
  (road city-loc-386 city-loc-31)
  (= (road-length city-loc-386 city-loc-31) 13)
  ; 683,2926 -> 717,3044
  (road city-loc-31 city-loc-386)
  (= (road-length city-loc-31 city-loc-386) 13)
  ; 717,3044 -> 857,3093
  (road city-loc-386 city-loc-37)
  (= (road-length city-loc-386 city-loc-37) 15)
  ; 857,3093 -> 717,3044
  (road city-loc-37 city-loc-386)
  (= (road-length city-loc-37 city-loc-386) 15)
  ; 640,852 -> 555,1032
  (road city-loc-387 city-loc-34)
  (= (road-length city-loc-387 city-loc-34) 20)
  ; 555,1032 -> 640,852
  (road city-loc-34 city-loc-387)
  (= (road-length city-loc-34 city-loc-387) 20)
  ; 640,852 -> 663,691
  (road city-loc-387 city-loc-144)
  (= (road-length city-loc-387 city-loc-144) 17)
  ; 663,691 -> 640,852
  (road city-loc-144 city-loc-387)
  (= (road-length city-loc-144 city-loc-387) 17)
  ; 640,852 -> 552,718
  (road city-loc-387 city-loc-191)
  (= (road-length city-loc-387 city-loc-191) 16)
  ; 552,718 -> 640,852
  (road city-loc-191 city-loc-387)
  (= (road-length city-loc-191 city-loc-387) 16)
  ; 640,852 -> 830,856
  (road city-loc-387 city-loc-286)
  (= (road-length city-loc-387 city-loc-286) 19)
  ; 830,856 -> 640,852
  (road city-loc-286 city-loc-387)
  (= (road-length city-loc-286 city-loc-387) 19)
  ; 640,852 -> 523,883
  (road city-loc-387 city-loc-354)
  (= (road-length city-loc-387 city-loc-354) 13)
  ; 523,883 -> 640,852
  (road city-loc-354 city-loc-387)
  (= (road-length city-loc-354 city-loc-387) 13)
  ; 358,1911 -> 281,2069
  (road city-loc-388 city-loc-180)
  (= (road-length city-loc-388 city-loc-180) 18)
  ; 281,2069 -> 358,1911
  (road city-loc-180 city-loc-388)
  (= (road-length city-loc-180 city-loc-388) 18)
  ; 358,1911 -> 396,2107
  (road city-loc-388 city-loc-229)
  (= (road-length city-loc-388 city-loc-229) 20)
  ; 396,2107 -> 358,1911
  (road city-loc-229 city-loc-388)
  (= (road-length city-loc-229 city-loc-388) 20)
  ; 358,1911 -> 216,1857
  (road city-loc-388 city-loc-268)
  (= (road-length city-loc-388 city-loc-268) 16)
  ; 216,1857 -> 358,1911
  (road city-loc-268 city-loc-388)
  (= (road-length city-loc-268 city-loc-388) 16)
  ; 634,587 -> 778,580
  (road city-loc-389 city-loc-19)
  (= (road-length city-loc-389 city-loc-19) 15)
  ; 778,580 -> 634,587
  (road city-loc-19 city-loc-389)
  (= (road-length city-loc-19 city-loc-389) 15)
  ; 634,587 -> 520,462
  (road city-loc-389 city-loc-59)
  (= (road-length city-loc-389 city-loc-59) 17)
  ; 520,462 -> 634,587
  (road city-loc-59 city-loc-389)
  (= (road-length city-loc-59 city-loc-389) 17)
  ; 634,587 -> 663,691
  (road city-loc-389 city-loc-144)
  (= (road-length city-loc-389 city-loc-144) 11)
  ; 663,691 -> 634,587
  (road city-loc-144 city-loc-389)
  (= (road-length city-loc-144 city-loc-389) 11)
  ; 634,587 -> 552,718
  (road city-loc-389 city-loc-191)
  (= (road-length city-loc-389 city-loc-191) 16)
  ; 552,718 -> 634,587
  (road city-loc-191 city-loc-389)
  (= (road-length city-loc-191 city-loc-389) 16)
  ; 634,587 -> 766,460
  (road city-loc-389 city-loc-203)
  (= (road-length city-loc-389 city-loc-203) 19)
  ; 766,460 -> 634,587
  (road city-loc-203 city-loc-389)
  (= (road-length city-loc-203 city-loc-389) 19)
  ; 2898,890 -> 2922,757
  (road city-loc-390 city-loc-87)
  (= (road-length city-loc-390 city-loc-87) 14)
  ; 2922,757 -> 2898,890
  (road city-loc-87 city-loc-390)
  (= (road-length city-loc-87 city-loc-390) 14)
  ; 2898,890 -> 3067,1001
  (road city-loc-390 city-loc-105)
  (= (road-length city-loc-390 city-loc-105) 21)
  ; 3067,1001 -> 2898,890
  (road city-loc-105 city-loc-390)
  (= (road-length city-loc-105 city-loc-390) 21)
  ; 2898,890 -> 2946,1011
  (road city-loc-390 city-loc-256)
  (= (road-length city-loc-390 city-loc-256) 13)
  ; 2946,1011 -> 2898,890
  (road city-loc-256 city-loc-390)
  (= (road-length city-loc-256 city-loc-390) 13)
  ; 2898,890 -> 2784,879
  (road city-loc-390 city-loc-339)
  (= (road-length city-loc-390 city-loc-339) 12)
  ; 2784,879 -> 2898,890
  (road city-loc-339 city-loc-390)
  (= (road-length city-loc-339 city-loc-390) 12)
  ; 2898,890 -> 3005,873
  (road city-loc-390 city-loc-342)
  (= (road-length city-loc-390 city-loc-342) 11)
  ; 3005,873 -> 2898,890
  (road city-loc-342 city-loc-390)
  (= (road-length city-loc-342 city-loc-390) 11)
  ; 2898,890 -> 2743,1016
  (road city-loc-390 city-loc-360)
  (= (road-length city-loc-390 city-loc-360) 20)
  ; 2743,1016 -> 2898,890
  (road city-loc-360 city-loc-390)
  (= (road-length city-loc-360 city-loc-390) 20)
  ; 3320,1535 -> 3110,1509
  (road city-loc-391 city-loc-79)
  (= (road-length city-loc-391 city-loc-79) 22)
  ; 3110,1509 -> 3320,1535
  (road city-loc-79 city-loc-391)
  (= (road-length city-loc-79 city-loc-391) 22)
  ; 3320,1535 -> 3279,1631
  (road city-loc-391 city-loc-237)
  (= (road-length city-loc-391 city-loc-237) 11)
  ; 3279,1631 -> 3320,1535
  (road city-loc-237 city-loc-391)
  (= (road-length city-loc-237 city-loc-391) 11)
  ; 3320,1535 -> 3261,1378
  (road city-loc-391 city-loc-289)
  (= (road-length city-loc-391 city-loc-289) 17)
  ; 3261,1378 -> 3320,1535
  (road city-loc-289 city-loc-391)
  (= (road-length city-loc-289 city-loc-391) 17)
  ; 3320,1535 -> 3357,1712
  (road city-loc-391 city-loc-312)
  (= (road-length city-loc-391 city-loc-312) 19)
  ; 3357,1712 -> 3320,1535
  (road city-loc-312 city-loc-391)
  (= (road-length city-loc-312 city-loc-391) 19)
  ; 371,412 -> 520,462
  (road city-loc-392 city-loc-59)
  (= (road-length city-loc-392 city-loc-59) 16)
  ; 520,462 -> 371,412
  (road city-loc-59 city-loc-392)
  (= (road-length city-loc-59 city-loc-392) 16)
  ; 371,412 -> 308,308
  (road city-loc-392 city-loc-106)
  (= (road-length city-loc-392 city-loc-106) 13)
  ; 308,308 -> 371,412
  (road city-loc-106 city-loc-392)
  (= (road-length city-loc-106 city-loc-392) 13)
  ; 371,412 -> 449,215
  (road city-loc-392 city-loc-152)
  (= (road-length city-loc-392 city-loc-152) 22)
  ; 449,215 -> 371,412
  (road city-loc-152 city-loc-392)
  (= (road-length city-loc-152 city-loc-392) 22)
  ; 371,412 -> 418,568
  (road city-loc-392 city-loc-311)
  (= (road-length city-loc-392 city-loc-311) 17)
  ; 418,568 -> 371,412
  (road city-loc-311 city-loc-392)
  (= (road-length city-loc-311 city-loc-392) 17)
  ; 371,412 -> 219,378
  (road city-loc-392 city-loc-316)
  (= (road-length city-loc-392 city-loc-316) 16)
  ; 219,378 -> 371,412
  (road city-loc-316 city-loc-392)
  (= (road-length city-loc-316 city-loc-392) 16)
  ; 1814,2703 -> 1699,2759
  (road city-loc-393 city-loc-88)
  (= (road-length city-loc-393 city-loc-88) 13)
  ; 1699,2759 -> 1814,2703
  (road city-loc-88 city-loc-393)
  (= (road-length city-loc-88 city-loc-393) 13)
  ; 1814,2703 -> 1830,2599
  (road city-loc-393 city-loc-114)
  (= (road-length city-loc-393 city-loc-114) 11)
  ; 1830,2599 -> 1814,2703
  (road city-loc-114 city-loc-393)
  (= (road-length city-loc-114 city-loc-393) 11)
  ; 1814,2703 -> 1736,2883
  (road city-loc-393 city-loc-247)
  (= (road-length city-loc-393 city-loc-247) 20)
  ; 1736,2883 -> 1814,2703
  (road city-loc-247 city-loc-393)
  (= (road-length city-loc-247 city-loc-393) 20)
  ; 1814,2703 -> 1926,2781
  (road city-loc-393 city-loc-272)
  (= (road-length city-loc-393 city-loc-272) 14)
  ; 1926,2781 -> 1814,2703
  (road city-loc-272 city-loc-393)
  (= (road-length city-loc-272 city-loc-393) 14)
  ; 1814,2703 -> 1626,2671
  (road city-loc-393 city-loc-349)
  (= (road-length city-loc-393 city-loc-349) 20)
  ; 1626,2671 -> 1814,2703
  (road city-loc-349 city-loc-393)
  (= (road-length city-loc-349 city-loc-393) 20)
  ; 965,762 -> 932,865
  (road city-loc-394 city-loc-17)
  (= (road-length city-loc-394 city-loc-17) 11)
  ; 932,865 -> 965,762
  (road city-loc-17 city-loc-394)
  (= (road-length city-loc-17 city-loc-394) 11)
  ; 965,762 -> 993,568
  (road city-loc-394 city-loc-231)
  (= (road-length city-loc-394 city-loc-231) 20)
  ; 993,568 -> 965,762
  (road city-loc-231 city-loc-394)
  (= (road-length city-loc-231 city-loc-394) 20)
  ; 965,762 -> 1110,706
  (road city-loc-394 city-loc-274)
  (= (road-length city-loc-394 city-loc-274) 16)
  ; 1110,706 -> 965,762
  (road city-loc-274 city-loc-394)
  (= (road-length city-loc-274 city-loc-394) 16)
  ; 965,762 -> 830,856
  (road city-loc-394 city-loc-286)
  (= (road-length city-loc-394 city-loc-286) 17)
  ; 830,856 -> 965,762
  (road city-loc-286 city-loc-394)
  (= (road-length city-loc-286 city-loc-394) 17)
  ; 965,762 -> 827,727
  (road city-loc-394 city-loc-293)
  (= (road-length city-loc-394 city-loc-293) 15)
  ; 827,727 -> 965,762
  (road city-loc-293 city-loc-394)
  (= (road-length city-loc-293 city-loc-394) 15)
  ; 965,762 -> 920,964
  (road city-loc-394 city-loc-308)
  (= (road-length city-loc-394 city-loc-308) 21)
  ; 920,964 -> 965,762
  (road city-loc-308 city-loc-394)
  (= (road-length city-loc-308 city-loc-394) 21)
  ; 1754,1981 -> 1775,2110
  (road city-loc-395 city-loc-12)
  (= (road-length city-loc-395 city-loc-12) 14)
  ; 1775,2110 -> 1754,1981
  (road city-loc-12 city-loc-395)
  (= (road-length city-loc-12 city-loc-395) 14)
  ; 1754,1981 -> 1853,2045
  (road city-loc-395 city-loc-67)
  (= (road-length city-loc-395 city-loc-67) 12)
  ; 1853,2045 -> 1754,1981
  (road city-loc-67 city-loc-395)
  (= (road-length city-loc-67 city-loc-395) 12)
  ; 1754,1981 -> 1952,1921
  (road city-loc-395 city-loc-77)
  (= (road-length city-loc-395 city-loc-77) 21)
  ; 1952,1921 -> 1754,1981
  (road city-loc-77 city-loc-395)
  (= (road-length city-loc-77 city-loc-395) 21)
  ; 1754,1981 -> 1612,1978
  (road city-loc-395 city-loc-202)
  (= (road-length city-loc-395 city-loc-202) 15)
  ; 1612,1978 -> 1754,1981
  (road city-loc-202 city-loc-395)
  (= (road-length city-loc-202 city-loc-395) 15)
  ; 1056,1234 -> 1231,1249
  (road city-loc-396 city-loc-20)
  (= (road-length city-loc-396 city-loc-20) 18)
  ; 1231,1249 -> 1056,1234
  (road city-loc-20 city-loc-396)
  (= (road-length city-loc-20 city-loc-396) 18)
  ; 1056,1234 -> 1109,1323
  (road city-loc-396 city-loc-107)
  (= (road-length city-loc-396 city-loc-107) 11)
  ; 1109,1323 -> 1056,1234
  (road city-loc-107 city-loc-396)
  (= (road-length city-loc-107 city-loc-396) 11)
  ; 1056,1234 -> 1161,1157
  (road city-loc-396 city-loc-175)
  (= (road-length city-loc-396 city-loc-175) 13)
  ; 1161,1157 -> 1056,1234
  (road city-loc-175 city-loc-396)
  (= (road-length city-loc-175 city-loc-396) 13)
  ; 1056,1234 -> 967,1324
  (road city-loc-396 city-loc-213)
  (= (road-length city-loc-396 city-loc-213) 13)
  ; 967,1324 -> 1056,1234
  (road city-loc-213 city-loc-396)
  (= (road-length city-loc-213 city-loc-396) 13)
  ; 1056,1234 -> 1025,1110
  (road city-loc-396 city-loc-347)
  (= (road-length city-loc-396 city-loc-347) 13)
  ; 1025,1110 -> 1056,1234
  (road city-loc-347 city-loc-396)
  (= (road-length city-loc-347 city-loc-396) 13)
  ; 1056,1234 -> 904,1195
  (road city-loc-396 city-loc-355)
  (= (road-length city-loc-396 city-loc-355) 16)
  ; 904,1195 -> 1056,1234
  (road city-loc-355 city-loc-396)
  (= (road-length city-loc-355 city-loc-396) 16)
  ; 1056,1234 -> 1120,1064
  (road city-loc-396 city-loc-375)
  (= (road-length city-loc-396 city-loc-375) 19)
  ; 1120,1064 -> 1056,1234
  (road city-loc-375 city-loc-396)
  (= (road-length city-loc-375 city-loc-396) 19)
  ; 38,2714 -> 73,2560
  (road city-loc-397 city-loc-83)
  (= (road-length city-loc-397 city-loc-83) 16)
  ; 73,2560 -> 38,2714
  (road city-loc-83 city-loc-397)
  (= (road-length city-loc-83 city-loc-397) 16)
  ; 38,2714 -> 143,2751
  (road city-loc-397 city-loc-147)
  (= (road-length city-loc-397 city-loc-147) 12)
  ; 143,2751 -> 38,2714
  (road city-loc-147 city-loc-397)
  (= (road-length city-loc-147 city-loc-397) 12)
  ; 2125,601 -> 2012,584
  (road city-loc-398 city-loc-76)
  (= (road-length city-loc-398 city-loc-76) 12)
  ; 2012,584 -> 2125,601
  (road city-loc-76 city-loc-398)
  (= (road-length city-loc-76 city-loc-398) 12)
  ; 2125,601 -> 2123,450
  (road city-loc-398 city-loc-134)
  (= (road-length city-loc-398 city-loc-134) 16)
  ; 2123,450 -> 2125,601
  (road city-loc-134 city-loc-398)
  (= (road-length city-loc-134 city-loc-398) 16)
  ; 2125,601 -> 2259,684
  (road city-loc-398 city-loc-165)
  (= (road-length city-loc-398 city-loc-165) 16)
  ; 2259,684 -> 2125,601
  (road city-loc-165 city-loc-398)
  (= (road-length city-loc-165 city-loc-398) 16)
  ; 116,1662 -> 9,1535
  (road city-loc-399 city-loc-16)
  (= (road-length city-loc-399 city-loc-16) 17)
  ; 9,1535 -> 116,1662
  (road city-loc-16 city-loc-399)
  (= (road-length city-loc-16 city-loc-399) 17)
  ; 116,1662 -> 193,1759
  (road city-loc-399 city-loc-56)
  (= (road-length city-loc-399 city-loc-56) 13)
  ; 193,1759 -> 116,1662
  (road city-loc-56 city-loc-399)
  (= (road-length city-loc-56 city-loc-399) 13)
  ; 116,1662 -> 194,1591
  (road city-loc-399 city-loc-358)
  (= (road-length city-loc-399 city-loc-358) 11)
  ; 194,1591 -> 116,1662
  (road city-loc-358 city-loc-399)
  (= (road-length city-loc-358 city-loc-399) 11)
  ; 2691,732 -> 2773,626
  (road city-loc-400 city-loc-86)
  (= (road-length city-loc-400 city-loc-86) 14)
  ; 2773,626 -> 2691,732
  (road city-loc-86 city-loc-400)
  (= (road-length city-loc-86 city-loc-400) 14)
  ; 2691,732 -> 2489,736
  (road city-loc-400 city-loc-151)
  (= (road-length city-loc-400 city-loc-151) 21)
  ; 2489,736 -> 2691,732
  (road city-loc-151 city-loc-400)
  (= (road-length city-loc-151 city-loc-400) 21)
  ; 2691,732 -> 2591,592
  (road city-loc-400 city-loc-241)
  (= (road-length city-loc-400 city-loc-241) 18)
  ; 2591,592 -> 2691,732
  (road city-loc-241 city-loc-400)
  (= (road-length city-loc-241 city-loc-400) 18)
  ; 2691,732 -> 2609,891
  (road city-loc-400 city-loc-299)
  (= (road-length city-loc-400 city-loc-299) 18)
  ; 2609,891 -> 2691,732
  (road city-loc-299 city-loc-400)
  (= (road-length city-loc-299 city-loc-400) 18)
  ; 2691,732 -> 2784,879
  (road city-loc-400 city-loc-339)
  (= (road-length city-loc-400 city-loc-339) 18)
  ; 2784,879 -> 2691,732
  (road city-loc-339 city-loc-400)
  (= (road-length city-loc-339 city-loc-400) 18)
  ; 2485,2617 -> 2629,2699
  (road city-loc-401 city-loc-28)
  (= (road-length city-loc-401 city-loc-28) 17)
  ; 2629,2699 -> 2485,2617
  (road city-loc-28 city-loc-401)
  (= (road-length city-loc-28 city-loc-401) 17)
  ; 2485,2617 -> 2362,2697
  (road city-loc-401 city-loc-46)
  (= (road-length city-loc-401 city-loc-46) 15)
  ; 2362,2697 -> 2485,2617
  (road city-loc-46 city-loc-401)
  (= (road-length city-loc-46 city-loc-401) 15)
  ; 2485,2617 -> 2585,2528
  (road city-loc-401 city-loc-57)
  (= (road-length city-loc-401 city-loc-57) 14)
  ; 2585,2528 -> 2485,2617
  (road city-loc-57 city-loc-401)
  (= (road-length city-loc-57 city-loc-401) 14)
  ; 2485,2617 -> 2284,2605
  (road city-loc-401 city-loc-162)
  (= (road-length city-loc-401 city-loc-162) 21)
  ; 2284,2605 -> 2485,2617
  (road city-loc-162 city-loc-401)
  (= (road-length city-loc-162 city-loc-401) 21)
  ; 3212,2569 -> 3316,2655
  (road city-loc-402 city-loc-55)
  (= (road-length city-loc-402 city-loc-55) 14)
  ; 3316,2655 -> 3212,2569
  (road city-loc-55 city-loc-402)
  (= (road-length city-loc-55 city-loc-402) 14)
  ; 3212,2569 -> 3197,2378
  (road city-loc-402 city-loc-149)
  (= (road-length city-loc-402 city-loc-149) 20)
  ; 3197,2378 -> 3212,2569
  (road city-loc-149 city-loc-402)
  (= (road-length city-loc-149 city-loc-402) 20)
  ; 3212,2569 -> 3349,2415
  (road city-loc-402 city-loc-164)
  (= (road-length city-loc-402 city-loc-164) 21)
  ; 3349,2415 -> 3212,2569
  (road city-loc-164 city-loc-402)
  (= (road-length city-loc-164 city-loc-402) 21)
  ; 3212,2569 -> 3099,2533
  (road city-loc-402 city-loc-321)
  (= (road-length city-loc-402 city-loc-321) 12)
  ; 3099,2533 -> 3212,2569
  (road city-loc-321 city-loc-402)
  (= (road-length city-loc-321 city-loc-402) 12)
  ; 3212,2569 -> 3100,2727
  (road city-loc-402 city-loc-325)
  (= (road-length city-loc-402 city-loc-325) 20)
  ; 3100,2727 -> 3212,2569
  (road city-loc-325 city-loc-402)
  (= (road-length city-loc-325 city-loc-402) 20)
  ; 2688,1418 -> 2576,1405
  (road city-loc-403 city-loc-9)
  (= (road-length city-loc-403 city-loc-9) 12)
  ; 2576,1405 -> 2688,1418
  (road city-loc-9 city-loc-403)
  (= (road-length city-loc-9 city-loc-403) 12)
  ; 2688,1418 -> 2532,1514
  (road city-loc-403 city-loc-26)
  (= (road-length city-loc-403 city-loc-26) 19)
  ; 2532,1514 -> 2688,1418
  (road city-loc-26 city-loc-403)
  (= (road-length city-loc-26 city-loc-403) 19)
  ; 2688,1418 -> 2780,1331
  (road city-loc-403 city-loc-200)
  (= (road-length city-loc-403 city-loc-200) 13)
  ; 2780,1331 -> 2688,1418
  (road city-loc-200 city-loc-403)
  (= (road-length city-loc-200 city-loc-403) 13)
  ; 2688,1418 -> 2634,1221
  (road city-loc-403 city-loc-323)
  (= (road-length city-loc-403 city-loc-323) 21)
  ; 2634,1221 -> 2688,1418
  (road city-loc-323 city-loc-403)
  (= (road-length city-loc-323 city-loc-403) 21)
  ; 2873,90 -> 2982,256
  (road city-loc-404 city-loc-120)
  (= (road-length city-loc-404 city-loc-120) 20)
  ; 2982,256 -> 2873,90
  (road city-loc-120 city-loc-404)
  (= (road-length city-loc-120 city-loc-404) 20)
  ; 2873,90 -> 2973,111
  (road city-loc-404 city-loc-163)
  (= (road-length city-loc-404 city-loc-163) 11)
  ; 2973,111 -> 2873,90
  (road city-loc-163 city-loc-404)
  (= (road-length city-loc-163 city-loc-404) 11)
  ; 2873,90 -> 2855,231
  (road city-loc-404 city-loc-196)
  (= (road-length city-loc-404 city-loc-196) 15)
  ; 2855,231 -> 2873,90
  (road city-loc-196 city-loc-404)
  (= (road-length city-loc-196 city-loc-404) 15)
  ; 2873,90 -> 2683,57
  (road city-loc-404 city-loc-319)
  (= (road-length city-loc-404 city-loc-319) 20)
  ; 2683,57 -> 2873,90
  (road city-loc-319 city-loc-404)
  (= (road-length city-loc-319 city-loc-404) 20)
  ; 60,326 -> 99,233
  (road city-loc-405 city-loc-128)
  (= (road-length city-loc-405 city-loc-128) 11)
  ; 99,233 -> 60,326
  (road city-loc-128 city-loc-405)
  (= (road-length city-loc-128 city-loc-405) 11)
  ; 60,326 -> 131,450
  (road city-loc-405 city-loc-174)
  (= (road-length city-loc-405 city-loc-174) 15)
  ; 131,450 -> 60,326
  (road city-loc-174 city-loc-405)
  (= (road-length city-loc-174 city-loc-405) 15)
  ; 60,326 -> 219,378
  (road city-loc-405 city-loc-316)
  (= (road-length city-loc-405 city-loc-316) 17)
  ; 219,378 -> 60,326
  (road city-loc-316 city-loc-405)
  (= (road-length city-loc-316 city-loc-405) 17)
  ; 3273,543 -> 3225,720
  (road city-loc-406 city-loc-104)
  (= (road-length city-loc-406 city-loc-104) 19)
  ; 3225,720 -> 3273,543
  (road city-loc-104 city-loc-406)
  (= (road-length city-loc-104 city-loc-406) 19)
  ; 3273,543 -> 3152,563
  (road city-loc-406 city-loc-270)
  (= (road-length city-loc-406 city-loc-270) 13)
  ; 3152,563 -> 3273,543
  (road city-loc-270 city-loc-406)
  (= (road-length city-loc-270 city-loc-406) 13)
  ; 565,3027 -> 636,2827
  (road city-loc-407 city-loc-5)
  (= (road-length city-loc-407 city-loc-5) 22)
  ; 636,2827 -> 565,3027
  (road city-loc-5 city-loc-407)
  (= (road-length city-loc-5 city-loc-407) 22)
  ; 565,3027 -> 486,3166
  (road city-loc-407 city-loc-8)
  (= (road-length city-loc-407 city-loc-8) 16)
  ; 486,3166 -> 565,3027
  (road city-loc-8 city-loc-407)
  (= (road-length city-loc-8 city-loc-407) 16)
  ; 565,3027 -> 683,2926
  (road city-loc-407 city-loc-31)
  (= (road-length city-loc-407 city-loc-31) 16)
  ; 683,2926 -> 565,3027
  (road city-loc-31 city-loc-407)
  (= (road-length city-loc-31 city-loc-407) 16)
  ; 565,3027 -> 483,2937
  (road city-loc-407 city-loc-210)
  (= (road-length city-loc-407 city-loc-210) 13)
  ; 483,2937 -> 565,3027
  (road city-loc-210 city-loc-407)
  (= (road-length city-loc-210 city-loc-407) 13)
  ; 565,3027 -> 388,3002
  (road city-loc-407 city-loc-278)
  (= (road-length city-loc-407 city-loc-278) 18)
  ; 388,3002 -> 565,3027
  (road city-loc-278 city-loc-407)
  (= (road-length city-loc-278 city-loc-407) 18)
  ; 565,3027 -> 576,3220
  (road city-loc-407 city-loc-324)
  (= (road-length city-loc-407 city-loc-324) 20)
  ; 576,3220 -> 565,3027
  (road city-loc-324 city-loc-407)
  (= (road-length city-loc-324 city-loc-407) 20)
  ; 565,3027 -> 717,3044
  (road city-loc-407 city-loc-386)
  (= (road-length city-loc-407 city-loc-386) 16)
  ; 717,3044 -> 565,3027
  (road city-loc-386 city-loc-407)
  (= (road-length city-loc-386 city-loc-407) 16)
  ; 63,3219 -> 156,3284
  (road city-loc-408 city-loc-15)
  (= (road-length city-loc-408 city-loc-15) 12)
  ; 156,3284 -> 63,3219
  (road city-loc-15 city-loc-408)
  (= (road-length city-loc-15 city-loc-408) 12)
  ; 63,3219 -> 32,3116
  (road city-loc-408 city-loc-126)
  (= (road-length city-loc-408 city-loc-126) 11)
  ; 32,3116 -> 63,3219
  (road city-loc-126 city-loc-408)
  (= (road-length city-loc-126 city-loc-408) 11)
  ; 63,3219 -> 40,3368
  (road city-loc-408 city-loc-317)
  (= (road-length city-loc-408 city-loc-317) 16)
  ; 40,3368 -> 63,3219
  (road city-loc-317 city-loc-408)
  (= (road-length city-loc-317 city-loc-408) 16)
  ; 3189,1064 -> 3098,1236
  (road city-loc-409 city-loc-103)
  (= (road-length city-loc-409 city-loc-103) 20)
  ; 3098,1236 -> 3189,1064
  (road city-loc-103 city-loc-409)
  (= (road-length city-loc-103 city-loc-409) 20)
  ; 3189,1064 -> 3067,1001
  (road city-loc-409 city-loc-105)
  (= (road-length city-loc-409 city-loc-105) 14)
  ; 3067,1001 -> 3189,1064
  (road city-loc-105 city-loc-409)
  (= (road-length city-loc-105 city-loc-409) 14)
  ; 3189,1064 -> 3350,1029
  (road city-loc-409 city-loc-179)
  (= (road-length city-loc-409 city-loc-179) 17)
  ; 3350,1029 -> 3189,1064
  (road city-loc-179 city-loc-409)
  (= (road-length city-loc-179 city-loc-409) 17)
  ; 3189,1064 -> 3068,1134
  (road city-loc-409 city-loc-290)
  (= (road-length city-loc-409 city-loc-290) 14)
  ; 3068,1134 -> 3189,1064
  (road city-loc-290 city-loc-409)
  (= (road-length city-loc-290 city-loc-409) 14)
  ; 3189,1064 -> 3289,1167
  (road city-loc-409 city-loc-338)
  (= (road-length city-loc-409 city-loc-338) 15)
  ; 3289,1167 -> 3189,1064
  (road city-loc-338 city-loc-409)
  (= (road-length city-loc-338 city-loc-409) 15)
  ; 3189,1064 -> 3232,1259
  (road city-loc-409 city-loc-377)
  (= (road-length city-loc-409 city-loc-377) 20)
  ; 3232,1259 -> 3189,1064
  (road city-loc-377 city-loc-409)
  (= (road-length city-loc-377 city-loc-409) 20)
  ; 3189,1064 -> 3254,982
  (road city-loc-409 city-loc-380)
  (= (road-length city-loc-409 city-loc-380) 11)
  ; 3254,982 -> 3189,1064
  (road city-loc-380 city-loc-409)
  (= (road-length city-loc-380 city-loc-409) 11)
  ; 17,2876 -> 143,2751
  (road city-loc-410 city-loc-147)
  (= (road-length city-loc-410 city-loc-147) 18)
  ; 143,2751 -> 17,2876
  (road city-loc-147 city-loc-410)
  (= (road-length city-loc-147 city-loc-410) 18)
  ; 17,2876 -> 89,2962
  (road city-loc-410 city-loc-283)
  (= (road-length city-loc-410 city-loc-283) 12)
  ; 89,2962 -> 17,2876
  (road city-loc-283 city-loc-410)
  (= (road-length city-loc-283 city-loc-410) 12)
  ; 17,2876 -> 38,2714
  (road city-loc-410 city-loc-397)
  (= (road-length city-loc-410 city-loc-397) 17)
  ; 38,2714 -> 17,2876
  (road city-loc-397 city-loc-410)
  (= (road-length city-loc-397 city-loc-410) 17)
  ; 3175,433 -> 3239,315
  (road city-loc-411 city-loc-85)
  (= (road-length city-loc-411 city-loc-85) 14)
  ; 3239,315 -> 3175,433
  (road city-loc-85 city-loc-411)
  (= (road-length city-loc-85 city-loc-411) 14)
  ; 3175,433 -> 3045,401
  (road city-loc-411 city-loc-99)
  (= (road-length city-loc-411 city-loc-99) 14)
  ; 3045,401 -> 3175,433
  (road city-loc-99 city-loc-411)
  (= (road-length city-loc-99 city-loc-411) 14)
  ; 3175,433 -> 3152,563
  (road city-loc-411 city-loc-270)
  (= (road-length city-loc-411 city-loc-270) 14)
  ; 3152,563 -> 3175,433
  (road city-loc-270 city-loc-411)
  (= (road-length city-loc-270 city-loc-411) 14)
  ; 3175,433 -> 3273,543
  (road city-loc-411 city-loc-406)
  (= (road-length city-loc-411 city-loc-406) 15)
  ; 3273,543 -> 3175,433
  (road city-loc-406 city-loc-411)
  (= (road-length city-loc-406 city-loc-411) 15)
  ; 2404,1192 -> 2514,1037
  (road city-loc-412 city-loc-2)
  (= (road-length city-loc-412 city-loc-2) 19)
  ; 2514,1037 -> 2404,1192
  (road city-loc-2 city-loc-412)
  (= (road-length city-loc-2 city-loc-412) 19)
  ; 2404,1192 -> 2333,1317
  (road city-loc-412 city-loc-45)
  (= (road-length city-loc-412 city-loc-45) 15)
  ; 2333,1317 -> 2404,1192
  (road city-loc-45 city-loc-412)
  (= (road-length city-loc-45 city-loc-412) 15)
  ; 2404,1192 -> 2498,1241
  (road city-loc-412 city-loc-276)
  (= (road-length city-loc-412 city-loc-276) 11)
  ; 2498,1241 -> 2404,1192
  (road city-loc-276 city-loc-412)
  (= (road-length city-loc-276 city-loc-412) 11)
  ; 2404,1192 -> 2199,1168
  (road city-loc-412 city-loc-288)
  (= (road-length city-loc-412 city-loc-288) 21)
  ; 2199,1168 -> 2404,1192
  (road city-loc-288 city-loc-412)
  (= (road-length city-loc-288 city-loc-412) 21)
  ; 2532,187 -> 2701,294
  (road city-loc-413 city-loc-108)
  (= (road-length city-loc-413 city-loc-108) 20)
  ; 2701,294 -> 2532,187
  (road city-loc-108 city-loc-413)
  (= (road-length city-loc-108 city-loc-413) 20)
  ; 2532,187 -> 2582,295
  (road city-loc-413 city-loc-248)
  (= (road-length city-loc-413 city-loc-248) 12)
  ; 2582,295 -> 2532,187
  (road city-loc-248 city-loc-413)
  (= (road-length city-loc-248 city-loc-413) 12)
  ; 2532,187 -> 2462,288
  (road city-loc-413 city-loc-271)
  (= (road-length city-loc-413 city-loc-271) 13)
  ; 2462,288 -> 2532,187
  (road city-loc-271 city-loc-413)
  (= (road-length city-loc-271 city-loc-413) 13)
  ; 2532,187 -> 2683,57
  (road city-loc-413 city-loc-319)
  (= (road-length city-loc-413 city-loc-319) 20)
  ; 2683,57 -> 2532,187
  (road city-loc-319 city-loc-413)
  (= (road-length city-loc-319 city-loc-413) 20)
  ; 768,2091 -> 886,2237
  (road city-loc-414 city-loc-6)
  (= (road-length city-loc-414 city-loc-6) 19)
  ; 886,2237 -> 768,2091
  (road city-loc-6 city-loc-414)
  (= (road-length city-loc-6 city-loc-414) 19)
  ; 768,2091 -> 686,2226
  (road city-loc-414 city-loc-7)
  (= (road-length city-loc-414 city-loc-7) 16)
  ; 686,2226 -> 768,2091
  (road city-loc-7 city-loc-414)
  (= (road-length city-loc-7 city-loc-414) 16)
  ; 768,2091 -> 945,1978
  (road city-loc-414 city-loc-221)
  (= (road-length city-loc-414 city-loc-221) 21)
  ; 945,1978 -> 768,2091
  (road city-loc-221 city-loc-414)
  (= (road-length city-loc-221 city-loc-414) 21)
  ; 768,2091 -> 567,2073
  (road city-loc-414 city-loc-320)
  (= (road-length city-loc-414 city-loc-320) 21)
  ; 567,2073 -> 768,2091
  (road city-loc-320 city-loc-414)
  (= (road-length city-loc-320 city-loc-414) 21)
  ; 768,2091 -> 668,2068
  (road city-loc-414 city-loc-356)
  (= (road-length city-loc-414 city-loc-356) 11)
  ; 668,2068 -> 768,2091
  (road city-loc-356 city-loc-414)
  (= (road-length city-loc-356 city-loc-414) 11)
  ; 768,2091 -> 771,1989
  (road city-loc-414 city-loc-381)
  (= (road-length city-loc-414 city-loc-381) 11)
  ; 771,1989 -> 768,2091
  (road city-loc-381 city-loc-414)
  (= (road-length city-loc-381 city-loc-414) 11)
  ; 2795,1503 -> 2858,1625
  (road city-loc-415 city-loc-69)
  (= (road-length city-loc-415 city-loc-69) 14)
  ; 2858,1625 -> 2795,1503
  (road city-loc-69 city-loc-415)
  (= (road-length city-loc-69 city-loc-415) 14)
  ; 2795,1503 -> 2780,1331
  (road city-loc-415 city-loc-200)
  (= (road-length city-loc-415 city-loc-200) 18)
  ; 2780,1331 -> 2795,1503
  (road city-loc-200 city-loc-415)
  (= (road-length city-loc-200 city-loc-415) 18)
  ; 2795,1503 -> 2715,1650
  (road city-loc-415 city-loc-294)
  (= (road-length city-loc-415 city-loc-294) 17)
  ; 2715,1650 -> 2795,1503
  (road city-loc-294 city-loc-415)
  (= (road-length city-loc-294 city-loc-415) 17)
  ; 2795,1503 -> 2688,1418
  (road city-loc-415 city-loc-403)
  (= (road-length city-loc-415 city-loc-403) 14)
  ; 2688,1418 -> 2795,1503
  (road city-loc-403 city-loc-415)
  (= (road-length city-loc-403 city-loc-415) 14)
  ; 3100,725 -> 3104,826
  (road city-loc-416 city-loc-65)
  (= (road-length city-loc-416 city-loc-65) 11)
  ; 3104,826 -> 3100,725
  (road city-loc-65 city-loc-416)
  (= (road-length city-loc-65 city-loc-416) 11)
  ; 3100,725 -> 2922,757
  (road city-loc-416 city-loc-87)
  (= (road-length city-loc-416 city-loc-87) 19)
  ; 2922,757 -> 3100,725
  (road city-loc-87 city-loc-416)
  (= (road-length city-loc-87 city-loc-416) 19)
  ; 3100,725 -> 3225,720
  (road city-loc-416 city-loc-104)
  (= (road-length city-loc-416 city-loc-104) 13)
  ; 3225,720 -> 3100,725
  (road city-loc-104 city-loc-416)
  (= (road-length city-loc-104 city-loc-416) 13)
  ; 3100,725 -> 3152,563
  (road city-loc-416 city-loc-270)
  (= (road-length city-loc-416 city-loc-270) 17)
  ; 3152,563 -> 3100,725
  (road city-loc-270 city-loc-416)
  (= (road-length city-loc-270 city-loc-416) 17)
  ; 3100,725 -> 3005,873
  (road city-loc-416 city-loc-342)
  (= (road-length city-loc-416 city-loc-342) 18)
  ; 3005,873 -> 3100,725
  (road city-loc-342 city-loc-416)
  (= (road-length city-loc-342 city-loc-416) 18)
  ; 1513,2577 -> 1559,2473
  (road city-loc-417 city-loc-100)
  (= (road-length city-loc-417 city-loc-100) 12)
  ; 1559,2473 -> 1513,2577
  (road city-loc-100 city-loc-417)
  (= (road-length city-loc-100 city-loc-417) 12)
  ; 1513,2577 -> 1626,2671
  (road city-loc-417 city-loc-349)
  (= (road-length city-loc-417 city-loc-349) 15)
  ; 1626,2671 -> 1513,2577
  (road city-loc-349 city-loc-417)
  (= (road-length city-loc-349 city-loc-417) 15)
  ; 1242,946 -> 1241,805
  (road city-loc-418 city-loc-169)
  (= (road-length city-loc-418 city-loc-169) 15)
  ; 1241,805 -> 1242,946
  (road city-loc-169 city-loc-418)
  (= (road-length city-loc-169 city-loc-418) 15)
  ; 1242,946 -> 1363,973
  (road city-loc-418 city-loc-207)
  (= (road-length city-loc-418 city-loc-207) 13)
  ; 1363,973 -> 1242,946
  (road city-loc-207 city-loc-418)
  (= (road-length city-loc-207 city-loc-418) 13)
  ; 1242,946 -> 1120,1064
  (road city-loc-418 city-loc-375)
  (= (road-length city-loc-418 city-loc-375) 17)
  ; 1120,1064 -> 1242,946
  (road city-loc-375 city-loc-418)
  (= (road-length city-loc-375 city-loc-418) 17)
  ; 1209,1778 -> 1237,1902
  (road city-loc-419 city-loc-30)
  (= (road-length city-loc-419 city-loc-30) 13)
  ; 1237,1902 -> 1209,1778
  (road city-loc-30 city-loc-419)
  (= (road-length city-loc-30 city-loc-419) 13)
  ; 1209,1778 -> 1094,1825
  (road city-loc-419 city-loc-89)
  (= (road-length city-loc-419 city-loc-89) 13)
  ; 1094,1825 -> 1209,1778
  (road city-loc-89 city-loc-419)
  (= (road-length city-loc-89 city-loc-419) 13)
  ; 1113,1628 -> 994,1524
  (road city-loc-420 city-loc-84)
  (= (road-length city-loc-420 city-loc-84) 16)
  ; 994,1524 -> 1113,1628
  (road city-loc-84 city-loc-420)
  (= (road-length city-loc-84 city-loc-420) 16)
  ; 1113,1628 -> 1094,1825
  (road city-loc-420 city-loc-89)
  (= (road-length city-loc-420 city-loc-89) 20)
  ; 1094,1825 -> 1113,1628
  (road city-loc-89 city-loc-420)
  (= (road-length city-loc-89 city-loc-420) 20)
  ; 1113,1628 -> 1187,1546
  (road city-loc-420 city-loc-92)
  (= (road-length city-loc-420 city-loc-92) 11)
  ; 1187,1546 -> 1113,1628
  (road city-loc-92 city-loc-420)
  (= (road-length city-loc-92 city-loc-420) 11)
  ; 1113,1628 -> 1103,1447
  (road city-loc-420 city-loc-96)
  (= (road-length city-loc-420 city-loc-96) 19)
  ; 1103,1447 -> 1113,1628
  (road city-loc-96 city-loc-420)
  (= (road-length city-loc-96 city-loc-420) 19)
  ; 1113,1628 -> 931,1641
  (road city-loc-420 city-loc-351)
  (= (road-length city-loc-420 city-loc-351) 19)
  ; 931,1641 -> 1113,1628
  (road city-loc-351 city-loc-420)
  (= (road-length city-loc-351 city-loc-420) 19)
  ; 1113,1628 -> 1209,1778
  (road city-loc-420 city-loc-419)
  (= (road-length city-loc-420 city-loc-419) 18)
  ; 1209,1778 -> 1113,1628
  (road city-loc-419 city-loc-420)
  (= (road-length city-loc-419 city-loc-420) 18)
  ; 2309,558 -> 2479,473
  (road city-loc-421 city-loc-119)
  (= (road-length city-loc-421 city-loc-119) 19)
  ; 2479,473 -> 2309,558
  (road city-loc-119 city-loc-421)
  (= (road-length city-loc-119 city-loc-421) 19)
  ; 2309,558 -> 2259,684
  (road city-loc-421 city-loc-165)
  (= (road-length city-loc-421 city-loc-165) 14)
  ; 2259,684 -> 2309,558
  (road city-loc-165 city-loc-421)
  (= (road-length city-loc-165 city-loc-421) 14)
  ; 2309,558 -> 2279,433
  (road city-loc-421 city-loc-218)
  (= (road-length city-loc-421 city-loc-218) 13)
  ; 2279,433 -> 2309,558
  (road city-loc-218 city-loc-421)
  (= (road-length city-loc-218 city-loc-421) 13)
  ; 2309,558 -> 2125,601
  (road city-loc-421 city-loc-398)
  (= (road-length city-loc-421 city-loc-398) 19)
  ; 2125,601 -> 2309,558
  (road city-loc-398 city-loc-421)
  (= (road-length city-loc-398 city-loc-421) 19)
  ; 3031,2033 -> 2843,2060
  (road city-loc-422 city-loc-25)
  (= (road-length city-loc-422 city-loc-25) 19)
  ; 2843,2060 -> 3031,2033
  (road city-loc-25 city-loc-422)
  (= (road-length city-loc-25 city-loc-422) 19)
  ; 3031,2033 -> 3071,2127
  (road city-loc-422 city-loc-74)
  (= (road-length city-loc-422 city-loc-74) 11)
  ; 3071,2127 -> 3031,2033
  (road city-loc-74 city-loc-422)
  (= (road-length city-loc-74 city-loc-422) 11)
  ; 3031,2033 -> 3024,1911
  (road city-loc-422 city-loc-98)
  (= (road-length city-loc-422 city-loc-98) 13)
  ; 3024,1911 -> 3031,2033
  (road city-loc-98 city-loc-422)
  (= (road-length city-loc-98 city-loc-422) 13)
  ; 3031,2033 -> 3210,1995
  (road city-loc-422 city-loc-158)
  (= (road-length city-loc-422 city-loc-158) 19)
  ; 3210,1995 -> 3031,2033
  (road city-loc-158 city-loc-422)
  (= (road-length city-loc-158 city-loc-422) 19)
  ; 3031,2033 -> 2956,2145
  (road city-loc-422 city-loc-233)
  (= (road-length city-loc-422 city-loc-233) 14)
  ; 2956,2145 -> 3031,2033
  (road city-loc-233 city-loc-422)
  (= (road-length city-loc-233 city-loc-422) 14)
  ; 3031,2033 -> 3218,2118
  (road city-loc-422 city-loc-252)
  (= (road-length city-loc-422 city-loc-252) 21)
  ; 3218,2118 -> 3031,2033
  (road city-loc-252 city-loc-422)
  (= (road-length city-loc-252 city-loc-422) 21)
  ; 1507,855 -> 1631,733
  (road city-loc-423 city-loc-58)
  (= (road-length city-loc-423 city-loc-58) 18)
  ; 1631,733 -> 1507,855
  (road city-loc-58 city-loc-423)
  (= (road-length city-loc-58 city-loc-423) 18)
  ; 1507,855 -> 1530,746
  (road city-loc-423 city-loc-60)
  (= (road-length city-loc-423 city-loc-60) 12)
  ; 1530,746 -> 1507,855
  (road city-loc-60 city-loc-423)
  (= (road-length city-loc-60 city-loc-423) 12)
  ; 1507,855 -> 1614,891
  (road city-loc-423 city-loc-137)
  (= (road-length city-loc-423 city-loc-137) 12)
  ; 1614,891 -> 1507,855
  (road city-loc-137 city-loc-423)
  (= (road-length city-loc-137 city-loc-423) 12)
  ; 1507,855 -> 1363,973
  (road city-loc-423 city-loc-207)
  (= (road-length city-loc-423 city-loc-207) 19)
  ; 1363,973 -> 1507,855
  (road city-loc-207 city-loc-423)
  (= (road-length city-loc-207 city-loc-423) 19)
  ; 1507,855 -> 1452,1059
  (road city-loc-423 city-loc-372)
  (= (road-length city-loc-423 city-loc-372) 22)
  ; 1452,1059 -> 1507,855
  (road city-loc-372 city-loc-423)
  (= (road-length city-loc-372 city-loc-423) 22)
  ; 136,3118 -> 156,3284
  (road city-loc-424 city-loc-15)
  (= (road-length city-loc-424 city-loc-15) 17)
  ; 156,3284 -> 136,3118
  (road city-loc-15 city-loc-424)
  (= (road-length city-loc-15 city-loc-424) 17)
  ; 136,3118 -> 32,3116
  (road city-loc-424 city-loc-126)
  (= (road-length city-loc-424 city-loc-126) 11)
  ; 32,3116 -> 136,3118
  (road city-loc-126 city-loc-424)
  (= (road-length city-loc-126 city-loc-424) 11)
  ; 136,3118 -> 89,2962
  (road city-loc-424 city-loc-283)
  (= (road-length city-loc-424 city-loc-283) 17)
  ; 89,2962 -> 136,3118
  (road city-loc-283 city-loc-424)
  (= (road-length city-loc-283 city-loc-424) 17)
  ; 136,3118 -> 288,3071
  (road city-loc-424 city-loc-291)
  (= (road-length city-loc-424 city-loc-291) 16)
  ; 288,3071 -> 136,3118
  (road city-loc-291 city-loc-424)
  (= (road-length city-loc-291 city-loc-424) 16)
  ; 136,3118 -> 63,3219
  (road city-loc-424 city-loc-408)
  (= (road-length city-loc-424 city-loc-408) 13)
  ; 63,3219 -> 136,3118
  (road city-loc-408 city-loc-424)
  (= (road-length city-loc-408 city-loc-424) 13)
  ; 908,2106 -> 886,2237
  (road city-loc-425 city-loc-6)
  (= (road-length city-loc-425 city-loc-6) 14)
  ; 886,2237 -> 908,2106
  (road city-loc-6 city-loc-425)
  (= (road-length city-loc-6 city-loc-425) 14)
  ; 908,2106 -> 945,1978
  (road city-loc-425 city-loc-221)
  (= (road-length city-loc-425 city-loc-221) 14)
  ; 945,1978 -> 908,2106
  (road city-loc-221 city-loc-425)
  (= (road-length city-loc-221 city-loc-425) 14)
  ; 908,2106 -> 1070,2014
  (road city-loc-425 city-loc-244)
  (= (road-length city-loc-425 city-loc-244) 19)
  ; 1070,2014 -> 908,2106
  (road city-loc-244 city-loc-425)
  (= (road-length city-loc-244 city-loc-425) 19)
  ; 908,2106 -> 771,1989
  (road city-loc-425 city-loc-381)
  (= (road-length city-loc-425 city-loc-381) 18)
  ; 771,1989 -> 908,2106
  (road city-loc-381 city-loc-425)
  (= (road-length city-loc-381 city-loc-425) 18)
  ; 908,2106 -> 768,2091
  (road city-loc-425 city-loc-414)
  (= (road-length city-loc-425 city-loc-414) 15)
  ; 768,2091 -> 908,2106
  (road city-loc-414 city-loc-425)
  (= (road-length city-loc-414 city-loc-425) 15)
  ; 3308,2037 -> 3275,2227
  (road city-loc-426 city-loc-109)
  (= (road-length city-loc-426 city-loc-109) 20)
  ; 3275,2227 -> 3308,2037
  (road city-loc-109 city-loc-426)
  (= (road-length city-loc-109 city-loc-426) 20)
  ; 3308,2037 -> 3210,1995
  (road city-loc-426 city-loc-158)
  (= (road-length city-loc-426 city-loc-158) 11)
  ; 3210,1995 -> 3308,2037
  (road city-loc-158 city-loc-426)
  (= (road-length city-loc-158 city-loc-426) 11)
  ; 3308,2037 -> 3218,2118
  (road city-loc-426 city-loc-252)
  (= (road-length city-loc-426 city-loc-252) 13)
  ; 3218,2118 -> 3308,2037
  (road city-loc-252 city-loc-426)
  (= (road-length city-loc-252 city-loc-426) 13)
  ; 1373,2724 -> 1447,2880
  (road city-loc-427 city-loc-40)
  (= (road-length city-loc-427 city-loc-40) 18)
  ; 1447,2880 -> 1373,2724
  (road city-loc-40 city-loc-427)
  (= (road-length city-loc-40 city-loc-427) 18)
  ; 1373,2724 -> 1216,2642
  (road city-loc-427 city-loc-361)
  (= (road-length city-loc-427 city-loc-361) 18)
  ; 1216,2642 -> 1373,2724
  (road city-loc-361 city-loc-427)
  (= (road-length city-loc-361 city-loc-427) 18)
  ; 1373,2724 -> 1513,2577
  (road city-loc-427 city-loc-417)
  (= (road-length city-loc-427 city-loc-417) 21)
  ; 1513,2577 -> 1373,2724
  (road city-loc-417 city-loc-427)
  (= (road-length city-loc-417 city-loc-427) 21)
  ; 2642,1513 -> 2576,1405
  (road city-loc-428 city-loc-9)
  (= (road-length city-loc-428 city-loc-9) 13)
  ; 2576,1405 -> 2642,1513
  (road city-loc-9 city-loc-428)
  (= (road-length city-loc-9 city-loc-428) 13)
  ; 2642,1513 -> 2532,1514
  (road city-loc-428 city-loc-26)
  (= (road-length city-loc-428 city-loc-26) 11)
  ; 2532,1514 -> 2642,1513
  (road city-loc-26 city-loc-428)
  (= (road-length city-loc-26 city-loc-428) 11)
  ; 2642,1513 -> 2504,1623
  (road city-loc-428 city-loc-73)
  (= (road-length city-loc-428 city-loc-73) 18)
  ; 2504,1623 -> 2642,1513
  (road city-loc-73 city-loc-428)
  (= (road-length city-loc-73 city-loc-428) 18)
  ; 2642,1513 -> 2612,1696
  (road city-loc-428 city-loc-172)
  (= (road-length city-loc-428 city-loc-172) 19)
  ; 2612,1696 -> 2642,1513
  (road city-loc-172 city-loc-428)
  (= (road-length city-loc-172 city-loc-428) 19)
  ; 2642,1513 -> 2715,1650
  (road city-loc-428 city-loc-294)
  (= (road-length city-loc-428 city-loc-294) 16)
  ; 2715,1650 -> 2642,1513
  (road city-loc-294 city-loc-428)
  (= (road-length city-loc-294 city-loc-428) 16)
  ; 2642,1513 -> 2688,1418
  (road city-loc-428 city-loc-403)
  (= (road-length city-loc-428 city-loc-403) 11)
  ; 2688,1418 -> 2642,1513
  (road city-loc-403 city-loc-428)
  (= (road-length city-loc-403 city-loc-428) 11)
  ; 2642,1513 -> 2795,1503
  (road city-loc-428 city-loc-415)
  (= (road-length city-loc-428 city-loc-415) 16)
  ; 2795,1503 -> 2642,1513
  (road city-loc-415 city-loc-428)
  (= (road-length city-loc-415 city-loc-428) 16)
  (at package-1 city-loc-298)
  (at package-2 city-loc-68)
  (at package-3 city-loc-259)
  (at package-4 city-loc-179)
  (at package-5 city-loc-347)
  (at package-6 city-loc-350)
  (at package-7 city-loc-247)
  (at package-8 city-loc-296)
  (at package-9 city-loc-96)
  (at package-10 city-loc-294)
  (at package-11 city-loc-28)
  (at package-12 city-loc-218)
  (at package-13 city-loc-150)
  (at package-14 city-loc-348)
  (at package-15 city-loc-23)
  (at package-16 city-loc-369)
  (at package-17 city-loc-383)
  (at package-18 city-loc-427)
  (at package-19 city-loc-331)
  (at package-20 city-loc-130)
  (at package-21 city-loc-287)
  (at package-22 city-loc-109)
  (at package-23 city-loc-380)
  (at package-24 city-loc-355)
  (at package-25 city-loc-29)
  (at package-26 city-loc-261)
  (at package-27 city-loc-370)
  (at package-28 city-loc-417)
  (at package-29 city-loc-357)
  (at package-30 city-loc-401)
  (at package-31 city-loc-428)
  (at package-32 city-loc-290)
  (at package-33 city-loc-34)
  (at package-34 city-loc-321)
  (at package-35 city-loc-207)
  (at package-36 city-loc-155)
  (at package-37 city-loc-246)
  (at package-38 city-loc-349)
  (at package-39 city-loc-176)
  (at package-40 city-loc-224)
  (at package-41 city-loc-83)
  (at package-42 city-loc-60)
  (at package-43 city-loc-349)
  (at package-44 city-loc-25)
  (at package-45 city-loc-209)
  (at package-46 city-loc-117)
  (at package-47 city-loc-386)
  (at package-48 city-loc-53)
  (at package-49 city-loc-207)
  (at package-50 city-loc-315)
  (at package-51 city-loc-400)
  (at package-52 city-loc-298)
  (at package-53 city-loc-132)
  (at package-54 city-loc-91)
  (at package-55 city-loc-261)
  (at package-56 city-loc-117)
  (at package-57 city-loc-52)
  (at package-58 city-loc-36)
  (at package-59 city-loc-117)
  (at package-60 city-loc-426)
  (at package-61 city-loc-34)
  (at package-62 city-loc-82)
  (at package-63 city-loc-17)
  (at package-64 city-loc-146)
  (at package-65 city-loc-142)
  (at package-66 city-loc-389)
  (at package-67 city-loc-16)
  (at package-68 city-loc-363)
  (at package-69 city-loc-398)
  (at package-70 city-loc-346)
  (at package-71 city-loc-276)
  (at package-72 city-loc-223)
  (at package-73 city-loc-9)
  (at package-74 city-loc-318)
  (at package-75 city-loc-406)
  (at package-76 city-loc-176)
  (at package-77 city-loc-201)
  (at package-78 city-loc-278)
  (at package-79 city-loc-19)
  (at package-80 city-loc-423)
  (at package-81 city-loc-369)
  (at package-82 city-loc-102)
  (at package-83 city-loc-101)
  (at package-84 city-loc-94)
  (at package-85 city-loc-343)
  (at package-86 city-loc-24)
  (at package-87 city-loc-257)
  (at package-88 city-loc-404)
  (at package-89 city-loc-407)
  (at package-90 city-loc-238)
  (at package-91 city-loc-329)
  (at package-92 city-loc-77)
  (at package-93 city-loc-305)
  (at package-94 city-loc-186)
  (at package-95 city-loc-370)
  (at package-96 city-loc-355)
  (at package-97 city-loc-360)
  (at package-98 city-loc-77)
  (at package-99 city-loc-1)
  (at package-100 city-loc-414)
  (at package-101 city-loc-220)
  (at package-102 city-loc-249)
  (at package-103 city-loc-212)
  (at package-104 city-loc-27)
  (at package-105 city-loc-280)
  (at package-106 city-loc-371)
  (at package-107 city-loc-377)
  (at package-108 city-loc-85)
  (at package-109 city-loc-124)
  (at package-110 city-loc-407)
  (at package-111 city-loc-395)
  (at package-112 city-loc-237)
  (at package-113 city-loc-323)
  (at package-114 city-loc-193)
  (at package-115 city-loc-293)
  (at package-116 city-loc-400)
  (at package-117 city-loc-113)
  (at package-118 city-loc-11)
  (at package-119 city-loc-67)
  (at package-120 city-loc-324)
  (at package-121 city-loc-153)
  (at package-122 city-loc-203)
  (at package-123 city-loc-262)
  (at package-124 city-loc-256)
  (at package-125 city-loc-189)
  (at package-126 city-loc-3)
  (at package-127 city-loc-2)
  (at package-128 city-loc-13)
  (at package-129 city-loc-110)
  (at package-130 city-loc-30)
  (at package-131 city-loc-78)
  (at package-132 city-loc-323)
  (at package-133 city-loc-318)
  (at package-134 city-loc-216)
  (at package-135 city-loc-156)
  (at package-136 city-loc-269)
  (at package-137 city-loc-408)
  (at package-138 city-loc-382)
  (at package-139 city-loc-173)
  (at package-140 city-loc-237)
  (at package-141 city-loc-171)
  (at package-142 city-loc-69)
  (at package-143 city-loc-350)
  (at package-144 city-loc-307)
  (at package-145 city-loc-95)
  (at package-146 city-loc-394)
  (at package-147 city-loc-358)
  (at package-148 city-loc-62)
  (at package-149 city-loc-215)
  (at package-150 city-loc-217)
  (at package-151 city-loc-170)
  (at package-152 city-loc-117)
  (at package-153 city-loc-326)
  (at package-154 city-loc-339)
  (at package-155 city-loc-423)
  (at package-156 city-loc-414)
  (at package-157 city-loc-357)
  (at package-158 city-loc-305)
  (at package-159 city-loc-278)
  (at package-160 city-loc-71)
  (at package-161 city-loc-86)
  (at package-162 city-loc-359)
  (at package-163 city-loc-257)
  (at package-164 city-loc-327)
  (at package-165 city-loc-270)
  (at package-166 city-loc-235)
  (at package-167 city-loc-421)
  (at package-168 city-loc-58)
  (at package-169 city-loc-155)
  (at package-170 city-loc-156)
  (at package-171 city-loc-415)
  (at package-172 city-loc-299)
  (at package-173 city-loc-225)
  (at package-174 city-loc-390)
  (at package-175 city-loc-98)
  (at package-176 city-loc-71)
  (at package-177 city-loc-427)
  (at package-178 city-loc-402)
  (at package-179 city-loc-274)
  (at package-180 city-loc-23)
  (at package-181 city-loc-10)
  (at package-182 city-loc-326)
  (at package-183 city-loc-346)
  (at package-184 city-loc-27)
  (at package-185 city-loc-31)
  (at package-186 city-loc-216)
  (at package-187 city-loc-242)
  (at package-188 city-loc-386)
  (at package-189 city-loc-310)
  (at package-190 city-loc-136)
  (at package-191 city-loc-256)
  (at package-192 city-loc-177)
  (at package-193 city-loc-149)
  (at package-194 city-loc-171)
  (at package-195 city-loc-70)
  (at package-196 city-loc-128)
  (at package-197 city-loc-240)
  (at package-198 city-loc-254)
  (at package-199 city-loc-423)
  (at package-200 city-loc-199)
  (at package-201 city-loc-144)
  (at package-202 city-loc-370)
  (at package-203 city-loc-403)
  (at package-204 city-loc-398)
  (at package-205 city-loc-144)
  (at package-206 city-loc-361)
  (at package-207 city-loc-157)
  (at package-208 city-loc-250)
  (at package-209 city-loc-339)
  (at package-210 city-loc-202)
  (at package-211 city-loc-215)
  (at package-212 city-loc-159)
  (at package-213 city-loc-326)
  (at package-214 city-loc-84)
  (at package-215 city-loc-386)
  (at package-216 city-loc-61)
  (at package-217 city-loc-162)
  (at package-218 city-loc-334)
  (at package-219 city-loc-51)
  (at package-220 city-loc-342)
  (at package-221 city-loc-403)
  (at package-222 city-loc-346)
  (at package-223 city-loc-192)
  (at package-224 city-loc-37)
  (at package-225 city-loc-402)
  (at package-226 city-loc-270)
  (at package-227 city-loc-281)
  (at package-228 city-loc-104)
  (at package-229 city-loc-69)
  (at package-230 city-loc-351)
  (at package-231 city-loc-217)
  (at package-232 city-loc-225)
  (at package-233 city-loc-128)
  (at package-234 city-loc-333)
  (at package-235 city-loc-399)
  (at package-236 city-loc-322)
  (at package-237 city-loc-303)
  (at package-238 city-loc-384)
  (at package-239 city-loc-227)
  (at package-240 city-loc-424)
  (at package-241 city-loc-36)
  (at package-242 city-loc-31)
  (at package-243 city-loc-46)
  (at package-244 city-loc-242)
  (at package-245 city-loc-393)
  (at package-246 city-loc-204)
  (at package-247 city-loc-195)
  (at package-248 city-loc-331)
  (at package-249 city-loc-320)
  (at package-250 city-loc-34)
  (at package-251 city-loc-25)
  (at package-252 city-loc-390)
  (at package-253 city-loc-192)
  (at package-254 city-loc-229)
  (at package-255 city-loc-341)
  (at package-256 city-loc-424)
  (at package-257 city-loc-202)
  (at package-258 city-loc-26)
  (at package-259 city-loc-339)
  (at package-260 city-loc-389)
  (at package-261 city-loc-103)
  (at package-262 city-loc-140)
  (at package-263 city-loc-132)
  (at package-264 city-loc-427)
  (at package-265 city-loc-271)
  (at package-266 city-loc-406)
  (at package-267 city-loc-155)
  (at package-268 city-loc-60)
  (at package-269 city-loc-266)
  (at package-270 city-loc-260)
  (at package-271 city-loc-269)
  (at package-272 city-loc-338)
  (at package-273 city-loc-404)
  (at package-274 city-loc-234)
  (at package-275 city-loc-411)
  (at package-276 city-loc-45)
  (at package-277 city-loc-216)
  (at package-278 city-loc-298)
  (at package-279 city-loc-227)
  (at package-280 city-loc-296)
  (at package-281 city-loc-368)
  (at package-282 city-loc-78)
  (at package-283 city-loc-189)
  (at package-284 city-loc-134)
  (at package-285 city-loc-388)
  (at package-286 city-loc-383)
  (at package-287 city-loc-116)
  (at package-288 city-loc-23)
  (at package-289 city-loc-353)
  (at package-290 city-loc-388)
  (at package-291 city-loc-218)
  (at package-292 city-loc-193)
  (at package-293 city-loc-358)
  (at package-294 city-loc-201)
  (at package-295 city-loc-10)
  (at package-296 city-loc-336)
  (at package-297 city-loc-193)
  (at package-298 city-loc-187)
  (at package-299 city-loc-409)
  (at package-300 city-loc-27)
  (at package-301 city-loc-374)
  (at package-302 city-loc-290)
  (at package-303 city-loc-56)
  (at package-304 city-loc-394)
  (at package-305 city-loc-154)
  (at package-306 city-loc-264)
  (at package-307 city-loc-15)
  (at package-308 city-loc-104)
  (at package-309 city-loc-357)
  (at package-310 city-loc-427)
  (at package-311 city-loc-12)
  (at package-312 city-loc-324)
  (at package-313 city-loc-356)
  (at package-314 city-loc-115)
  (at package-315 city-loc-358)
  (at package-316 city-loc-373)
  (at package-317 city-loc-322)
  (at package-318 city-loc-424)
  (at package-319 city-loc-122)
  (at package-320 city-loc-249)
  (at package-321 city-loc-60)
  (at package-322 city-loc-154)
  (at package-323 city-loc-20)
  (at package-324 city-loc-19)
  (at package-325 city-loc-216)
  (at package-326 city-loc-297)
  (at package-327 city-loc-410)
  (at package-328 city-loc-88)
  (at package-329 city-loc-278)
  (at package-330 city-loc-296)
  (at package-331 city-loc-82)
  (at package-332 city-loc-317)
  (at package-333 city-loc-412)
  (at package-334 city-loc-114)
  (at package-335 city-loc-54)
  (at package-336 city-loc-79)
  (at package-337 city-loc-198)
  (at package-338 city-loc-102)
  (at package-339 city-loc-228)
  (at package-340 city-loc-270)
  (at package-341 city-loc-51)
  (at package-342 city-loc-248)
  (at package-343 city-loc-362)
  (at package-344 city-loc-201)
  (at package-345 city-loc-411)
  (at package-346 city-loc-165)
  (at package-347 city-loc-278)
  (at package-348 city-loc-173)
  (at package-349 city-loc-311)
  (at package-350 city-loc-3)
  (at package-351 city-loc-346)
  (at package-352 city-loc-39)
  (at package-353 city-loc-7)
  (at package-354 city-loc-87)
  (at package-355 city-loc-203)
  (at package-356 city-loc-45)
  (at package-357 city-loc-309)
  (at package-358 city-loc-36)
  (at package-359 city-loc-347)
  (at package-360 city-loc-284)
  (at package-361 city-loc-178)
  (at package-362 city-loc-119)
  (at package-363 city-loc-369)
  (at package-364 city-loc-152)
  (at package-365 city-loc-230)
  (at package-366 city-loc-214)
  (at package-367 city-loc-193)
  (at package-368 city-loc-111)
  (at package-369 city-loc-413)
  (at package-370 city-loc-389)
  (at package-371 city-loc-113)
  (at package-372 city-loc-298)
  (at package-373 city-loc-117)
  (at package-374 city-loc-177)
  (at package-375 city-loc-208)
  (at package-376 city-loc-405)
  (at package-377 city-loc-167)
  (at package-378 city-loc-385)
  (at package-379 city-loc-345)
  (at package-380 city-loc-159)
  (at package-381 city-loc-319)
  (at package-382 city-loc-378)
  (at package-383 city-loc-62)
  (at package-384 city-loc-316)
  (at package-385 city-loc-228)
  (at package-386 city-loc-381)
  (at package-387 city-loc-35)
  (at package-388 city-loc-11)
  (at package-389 city-loc-14)
  (at package-390 city-loc-419)
  (at package-391 city-loc-225)
  (at package-392 city-loc-322)
  (at package-393 city-loc-358)
  (at package-394 city-loc-291)
  (at package-395 city-loc-360)
  (at package-396 city-loc-157)
  (at package-397 city-loc-132)
  (at package-398 city-loc-349)
  (at package-399 city-loc-39)
  (at package-400 city-loc-384)
  (at package-401 city-loc-335)
  (at package-402 city-loc-1)
  (at package-403 city-loc-220)
  (at package-404 city-loc-292)
  (at package-405 city-loc-46)
  (at package-406 city-loc-390)
  (at package-407 city-loc-191)
  (at package-408 city-loc-7)
  (at package-409 city-loc-366)
  (at package-410 city-loc-239)
  (at package-411 city-loc-335)
  (at package-412 city-loc-34)
  (at package-413 city-loc-60)
  (at package-414 city-loc-277)
  (at package-415 city-loc-356)
  (at package-416 city-loc-269)
  (at package-417 city-loc-124)
  (at package-418 city-loc-365)
  (at package-419 city-loc-127)
  (at package-420 city-loc-125)
  (at package-421 city-loc-330)
  (at package-422 city-loc-415)
  (at package-423 city-loc-287)
  (at package-424 city-loc-2)
  (at package-425 city-loc-393)
  (at package-426 city-loc-262)
  (at package-427 city-loc-249)
  (at package-428 city-loc-104)
  (at truck-1 city-loc-340)
  (capacity truck-1 capacity-4)
  (at truck-2 city-loc-256)
  (capacity truck-2 capacity-3)
  (at truck-3 city-loc-143)
  (capacity truck-3 capacity-2)
  (at truck-4 city-loc-80)
  (capacity truck-4 capacity-3)
  (at truck-5 city-loc-236)
  (capacity truck-5 capacity-4)
  (at truck-6 city-loc-333)
  (capacity truck-6 capacity-3)
  (at truck-7 city-loc-284)
  (capacity truck-7 capacity-4)
  (at truck-8 city-loc-351)
  (capacity truck-8 capacity-4)
  (at truck-9 city-loc-151)
  (capacity truck-9 capacity-2)
  (at truck-10 city-loc-205)
  (capacity truck-10 capacity-4)
  (at truck-11 city-loc-418)
  (capacity truck-11 capacity-2)
  (at truck-12 city-loc-306)
  (capacity truck-12 capacity-2)
  (at truck-13 city-loc-320)
  (capacity truck-13 capacity-3)
  (at truck-14 city-loc-170)
  (capacity truck-14 capacity-2)
  (at truck-15 city-loc-104)
  (capacity truck-15 capacity-4)
  (at truck-16 city-loc-427)
  (capacity truck-16 capacity-3)
  (at truck-17 city-loc-121)
  (capacity truck-17 capacity-4)
  (at truck-18 city-loc-167)
  (capacity truck-18 capacity-2)
  (at truck-19 city-loc-227)
  (capacity truck-19 capacity-2)
  (at truck-20 city-loc-75)
  (capacity truck-20 capacity-2)
  (at truck-21 city-loc-286)
  (capacity truck-21 capacity-4)
  (at truck-22 city-loc-39)
  (capacity truck-22 capacity-2)
  (at truck-23 city-loc-242)
  (capacity truck-23 capacity-4)
 )
 (:goal (and
  (at package-1 city-loc-130)
  (at package-2 city-loc-415)
  (at package-3 city-loc-361)
  (at package-4 city-loc-308)
  (at package-5 city-loc-317)
  (at package-6 city-loc-256)
  (at package-7 city-loc-306)
  (at package-8 city-loc-137)
  (at package-9 city-loc-130)
  (at package-10 city-loc-291)
  (at package-11 city-loc-186)
  (at package-12 city-loc-138)
  (at package-13 city-loc-401)
  (at package-14 city-loc-156)
  (at package-15 city-loc-14)
  (at package-16 city-loc-365)
  (at package-17 city-loc-120)
  (at package-18 city-loc-178)
  (at package-19 city-loc-147)
  (at package-20 city-loc-97)
  (at package-21 city-loc-95)
  (at package-22 city-loc-86)
  (at package-23 city-loc-331)
  (at package-24 city-loc-99)
  (at package-25 city-loc-134)
  (at package-26 city-loc-404)
  (at package-27 city-loc-239)
  (at package-28 city-loc-299)
  (at package-29 city-loc-317)
  (at package-30 city-loc-192)
  (at package-31 city-loc-313)
  (at package-32 city-loc-125)
  (at package-33 city-loc-99)
  (at package-34 city-loc-120)
  (at package-35 city-loc-302)
  (at package-36 city-loc-76)
  (at package-37 city-loc-35)
  (at package-38 city-loc-86)
  (at package-39 city-loc-244)
  (at package-40 city-loc-200)
  (at package-41 city-loc-9)
  (at package-42 city-loc-417)
  (at package-43 city-loc-413)
  (at package-44 city-loc-158)
  (at package-45 city-loc-309)
  (at package-46 city-loc-233)
  (at package-47 city-loc-330)
  (at package-48 city-loc-217)
  (at package-49 city-loc-68)
  (at package-50 city-loc-379)
  (at package-51 city-loc-205)
  (at package-52 city-loc-418)
  (at package-53 city-loc-406)
  (at package-54 city-loc-363)
  (at package-55 city-loc-388)
  (at package-56 city-loc-250)
  (at package-57 city-loc-109)
  (at package-58 city-loc-159)
  (at package-59 city-loc-19)
  (at package-60 city-loc-118)
  (at package-61 city-loc-325)
  (at package-62 city-loc-427)
  (at package-63 city-loc-206)
  (at package-64 city-loc-61)
  (at package-65 city-loc-320)
  (at package-66 city-loc-21)
  (at package-67 city-loc-131)
  (at package-68 city-loc-405)
  (at package-69 city-loc-286)
  (at package-70 city-loc-225)
  (at package-71 city-loc-299)
  (at package-72 city-loc-249)
  (at package-73 city-loc-405)
  (at package-74 city-loc-137)
  (at package-75 city-loc-216)
  (at package-76 city-loc-270)
  (at package-77 city-loc-14)
  (at package-78 city-loc-150)
  (at package-79 city-loc-245)
  (at package-80 city-loc-146)
  (at package-81 city-loc-189)
  (at package-82 city-loc-347)
  (at package-83 city-loc-396)
  (at package-84 city-loc-62)
  (at package-85 city-loc-50)
  (at package-86 city-loc-399)
  (at package-87 city-loc-131)
  (at package-88 city-loc-123)
  (at package-89 city-loc-418)
  (at package-90 city-loc-134)
  (at package-91 city-loc-1)
  (at package-92 city-loc-106)
  (at package-93 city-loc-422)
  (at package-94 city-loc-327)
  (at package-95 city-loc-236)
  (at package-96 city-loc-304)
  (at package-97 city-loc-304)
  (at package-98 city-loc-21)
  (at package-99 city-loc-202)
  (at package-100 city-loc-64)
  (at package-101 city-loc-169)
  (at package-102 city-loc-208)
  (at package-103 city-loc-181)
  (at package-104 city-loc-299)
  (at package-105 city-loc-350)
  (at package-106 city-loc-284)
  (at package-107 city-loc-210)
  (at package-108 city-loc-267)
  (at package-109 city-loc-109)
  (at package-110 city-loc-7)
  (at package-111 city-loc-404)
  (at package-112 city-loc-117)
  (at package-113 city-loc-421)
  (at package-114 city-loc-325)
  (at package-115 city-loc-60)
  (at package-116 city-loc-403)
  (at package-117 city-loc-403)
  (at package-118 city-loc-47)
  (at package-119 city-loc-26)
  (at package-120 city-loc-111)
  (at package-121 city-loc-125)
  (at package-122 city-loc-296)
  (at package-123 city-loc-73)
  (at package-124 city-loc-132)
  (at package-125 city-loc-353)
  (at package-126 city-loc-82)
  (at package-127 city-loc-88)
  (at package-128 city-loc-29)
  (at package-129 city-loc-100)
  (at package-130 city-loc-215)
  (at package-131 city-loc-251)
  (at package-132 city-loc-163)
  (at package-133 city-loc-425)
  (at package-134 city-loc-299)
  (at package-135 city-loc-80)
  (at package-136 city-loc-176)
  (at package-137 city-loc-264)
  (at package-138 city-loc-5)
  (at package-139 city-loc-280)
  (at package-140 city-loc-275)
  (at package-141 city-loc-173)
  (at package-142 city-loc-77)
  (at package-143 city-loc-38)
  (at package-144 city-loc-383)
  (at package-145 city-loc-309)
  (at package-146 city-loc-339)
  (at package-147 city-loc-196)
  (at package-148 city-loc-387)
  (at package-149 city-loc-288)
  (at package-150 city-loc-331)
  (at package-151 city-loc-258)
  (at package-152 city-loc-10)
  (at package-153 city-loc-380)
  (at package-154 city-loc-347)
  (at package-155 city-loc-399)
  (at package-156 city-loc-388)
  (at package-157 city-loc-154)
  (at package-158 city-loc-245)
  (at package-159 city-loc-253)
  (at package-160 city-loc-60)
  (at package-161 city-loc-239)
  (at package-162 city-loc-306)
  (at package-163 city-loc-204)
  (at package-164 city-loc-150)
  (at package-165 city-loc-79)
  (at package-166 city-loc-195)
  (at package-167 city-loc-374)
  (at package-168 city-loc-220)
  (at package-169 city-loc-182)
  (at package-170 city-loc-71)
  (at package-171 city-loc-47)
  (at package-172 city-loc-397)
  (at package-173 city-loc-131)
  (at package-174 city-loc-293)
  (at package-175 city-loc-205)
  (at package-176 city-loc-159)
  (at package-177 city-loc-136)
  (at package-178 city-loc-182)
  (at package-179 city-loc-167)
  (at package-180 city-loc-344)
  (at package-181 city-loc-361)
  (at package-182 city-loc-186)
  (at package-183 city-loc-35)
  (at package-184 city-loc-16)
  (at package-185 city-loc-2)
  (at package-186 city-loc-404)
  (at package-187 city-loc-346)
  (at package-188 city-loc-226)
  (at package-189 city-loc-28)
  (at package-190 city-loc-44)
  (at package-191 city-loc-120)
  (at package-192 city-loc-59)
  (at package-193 city-loc-26)
  (at package-194 city-loc-321)
  (at package-195 city-loc-329)
  (at package-196 city-loc-131)
  (at package-197 city-loc-54)
  (at package-198 city-loc-181)
  (at package-199 city-loc-85)
  (at package-200 city-loc-63)
  (at package-201 city-loc-289)
  (at package-202 city-loc-422)
  (at package-203 city-loc-379)
  (at package-204 city-loc-132)
  (at package-205 city-loc-357)
  (at package-206 city-loc-273)
  (at package-207 city-loc-307)
  (at package-208 city-loc-301)
  (at package-209 city-loc-300)
  (at package-210 city-loc-30)
  (at package-211 city-loc-307)
  (at package-212 city-loc-113)
  (at package-213 city-loc-421)
  (at package-214 city-loc-299)
  (at package-215 city-loc-358)
  (at package-216 city-loc-411)
  (at package-217 city-loc-409)
  (at package-218 city-loc-61)
  (at package-219 city-loc-200)
  (at package-220 city-loc-357)
  (at package-221 city-loc-147)
  (at package-222 city-loc-333)
  (at package-223 city-loc-223)
  (at package-224 city-loc-117)
  (at package-225 city-loc-414)
  (at package-226 city-loc-425)
  (at package-227 city-loc-86)
  (at package-228 city-loc-350)
  (at package-229 city-loc-271)
  (at package-230 city-loc-66)
  (at package-231 city-loc-331)
  (at package-232 city-loc-146)
  (at package-233 city-loc-166)
  (at package-234 city-loc-421)
  (at package-235 city-loc-90)
  (at package-236 city-loc-229)
  (at package-237 city-loc-119)
  (at package-238 city-loc-59)
  (at package-239 city-loc-178)
  (at package-240 city-loc-168)
  (at package-241 city-loc-312)
  (at package-242 city-loc-51)
  (at package-243 city-loc-74)
  (at package-244 city-loc-129)
  (at package-245 city-loc-419)
  (at package-246 city-loc-399)
  (at package-247 city-loc-68)
  (at package-248 city-loc-296)
  (at package-249 city-loc-239)
  (at package-250 city-loc-175)
  (at package-251 city-loc-261)
  (at package-252 city-loc-339)
  (at package-253 city-loc-394)
  (at package-254 city-loc-38)
  (at package-255 city-loc-168)
  (at package-256 city-loc-237)
  (at package-257 city-loc-22)
  (at package-258 city-loc-96)
  (at package-259 city-loc-190)
  (at package-260 city-loc-79)
  (at package-261 city-loc-66)
  (at package-262 city-loc-240)
  (at package-263 city-loc-97)
  (at package-264 city-loc-109)
  (at package-265 city-loc-38)
  (at package-266 city-loc-226)
  (at package-267 city-loc-172)
  (at package-268 city-loc-309)
  (at package-269 city-loc-125)
  (at package-270 city-loc-158)
  (at package-271 city-loc-231)
  (at package-272 city-loc-149)
  (at package-273 city-loc-223)
  (at package-274 city-loc-204)
  (at package-275 city-loc-16)
  (at package-276 city-loc-326)
  (at package-277 city-loc-292)
  (at package-278 city-loc-272)
  (at package-279 city-loc-369)
  (at package-280 city-loc-236)
  (at package-281 city-loc-50)
  (at package-282 city-loc-250)
  (at package-283 city-loc-318)
  (at package-284 city-loc-173)
  (at package-285 city-loc-171)
  (at package-286 city-loc-404)
  (at package-287 city-loc-391)
  (at package-288 city-loc-244)
  (at package-289 city-loc-413)
  (at package-290 city-loc-247)
  (at package-291 city-loc-278)
  (at package-292 city-loc-284)
  (at package-293 city-loc-26)
  (at package-294 city-loc-134)
  (at package-295 city-loc-244)
  (at package-296 city-loc-188)
  (at package-297 city-loc-403)
  (at package-298 city-loc-8)
  (at package-299 city-loc-371)
  (at package-300 city-loc-30)
  (at package-301 city-loc-368)
  (at package-302 city-loc-132)
  (at package-303 city-loc-267)
  (at package-304 city-loc-341)
  (at package-305 city-loc-218)
  (at package-306 city-loc-278)
  (at package-307 city-loc-220)
  (at package-308 city-loc-45)
  (at package-309 city-loc-103)
  (at package-310 city-loc-60)
  (at package-311 city-loc-21)
  (at package-312 city-loc-199)
  (at package-313 city-loc-160)
  (at package-314 city-loc-204)
  (at package-315 city-loc-2)
  (at package-316 city-loc-73)
  (at package-317 city-loc-252)
  (at package-318 city-loc-410)
  (at package-319 city-loc-141)
  (at package-320 city-loc-266)
  (at package-321 city-loc-198)
  (at package-322 city-loc-153)
  (at package-323 city-loc-319)
  (at package-324 city-loc-242)
  (at package-325 city-loc-303)
  (at package-326 city-loc-122)
  (at package-327 city-loc-378)
  (at package-328 city-loc-175)
  (at package-329 city-loc-40)
  (at package-330 city-loc-115)
  (at package-331 city-loc-266)
  (at package-332 city-loc-334)
  (at package-333 city-loc-202)
  (at package-334 city-loc-155)
  (at package-335 city-loc-145)
  (at package-336 city-loc-128)
  (at package-337 city-loc-265)
  (at package-338 city-loc-394)
  (at package-339 city-loc-146)
  (at package-340 city-loc-283)
  (at package-341 city-loc-40)
  (at package-342 city-loc-252)
  (at package-343 city-loc-51)
  (at package-344 city-loc-349)
  (at package-345 city-loc-126)
  (at package-346 city-loc-55)
  (at package-347 city-loc-19)
  (at package-348 city-loc-414)
  (at package-349 city-loc-209)
  (at package-350 city-loc-269)
  (at package-351 city-loc-412)
  (at package-352 city-loc-207)
  (at package-353 city-loc-406)
  (at package-354 city-loc-352)
  (at package-355 city-loc-132)
  (at package-356 city-loc-310)
  (at package-357 city-loc-390)
  (at package-358 city-loc-191)
  (at package-359 city-loc-133)
  (at package-360 city-loc-172)
  (at package-361 city-loc-398)
  (at package-362 city-loc-388)
  (at package-363 city-loc-86)
  (at package-364 city-loc-18)
  (at package-365 city-loc-202)
  (at package-366 city-loc-415)
  (at package-367 city-loc-250)
  (at package-368 city-loc-168)
  (at package-369 city-loc-251)
  (at package-370 city-loc-254)
  (at package-371 city-loc-162)
  (at package-372 city-loc-404)
  (at package-373 city-loc-249)
  (at package-374 city-loc-414)
  (at package-375 city-loc-347)
  (at package-376 city-loc-122)
  (at package-377 city-loc-128)
  (at package-378 city-loc-88)
  (at package-379 city-loc-380)
  (at package-380 city-loc-36)
  (at package-381 city-loc-336)
  (at package-382 city-loc-314)
  (at package-383 city-loc-351)
  (at package-384 city-loc-287)
  (at package-385 city-loc-67)
  (at package-386 city-loc-79)
  (at package-387 city-loc-23)
  (at package-388 city-loc-395)
  (at package-389 city-loc-314)
  (at package-390 city-loc-203)
  (at package-391 city-loc-216)
  (at package-392 city-loc-300)
  (at package-393 city-loc-354)
  (at package-394 city-loc-128)
  (at package-395 city-loc-291)
  (at package-396 city-loc-251)
  (at package-397 city-loc-28)
  (at package-398 city-loc-129)
  (at package-399 city-loc-355)
  (at package-400 city-loc-93)
  (at package-401 city-loc-341)
  (at package-402 city-loc-254)
  (at package-403 city-loc-374)
  (at package-404 city-loc-18)
  (at package-405 city-loc-67)
  (at package-406 city-loc-154)
  (at package-407 city-loc-234)
  (at package-408 city-loc-169)
  (at package-409 city-loc-129)
  (at package-410 city-loc-218)
  (at package-411 city-loc-297)
  (at package-412 city-loc-256)
  (at package-413 city-loc-374)
  (at package-414 city-loc-356)
  (at package-415 city-loc-311)
  (at package-416 city-loc-189)
  (at package-417 city-loc-149)
  (at package-418 city-loc-349)
  (at package-419 city-loc-164)
  (at package-420 city-loc-297)
  (at package-421 city-loc-170)
  (at package-422 city-loc-242)
  (at package-423 city-loc-45)
  (at package-424 city-loc-159)
  (at package-425 city-loc-156)
  (at package-426 city-loc-224)
  (at package-427 city-loc-201)
  (at package-428 city-loc-281)
 ))
 (:metric minimize (total-cost))
)
