; Transport city-sequential-480nodes-1000size-3degree-100mindistance-26trucks-480packages-10seed

(define (problem transport-city-sequential-480nodes-1000size-3degree-100mindistance-26trucks-480packages-10seed)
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
  city-loc-429 - location
  city-loc-430 - location
  city-loc-431 - location
  city-loc-432 - location
  city-loc-433 - location
  city-loc-434 - location
  city-loc-435 - location
  city-loc-436 - location
  city-loc-437 - location
  city-loc-438 - location
  city-loc-439 - location
  city-loc-440 - location
  city-loc-441 - location
  city-loc-442 - location
  city-loc-443 - location
  city-loc-444 - location
  city-loc-445 - location
  city-loc-446 - location
  city-loc-447 - location
  city-loc-448 - location
  city-loc-449 - location
  city-loc-450 - location
  city-loc-451 - location
  city-loc-452 - location
  city-loc-453 - location
  city-loc-454 - location
  city-loc-455 - location
  city-loc-456 - location
  city-loc-457 - location
  city-loc-458 - location
  city-loc-459 - location
  city-loc-460 - location
  city-loc-461 - location
  city-loc-462 - location
  city-loc-463 - location
  city-loc-464 - location
  city-loc-465 - location
  city-loc-466 - location
  city-loc-467 - location
  city-loc-468 - location
  city-loc-469 - location
  city-loc-470 - location
  city-loc-471 - location
  city-loc-472 - location
  city-loc-473 - location
  city-loc-474 - location
  city-loc-475 - location
  city-loc-476 - location
  city-loc-477 - location
  city-loc-478 - location
  city-loc-479 - location
  city-loc-480 - location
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
  truck-24 - vehicle
  truck-25 - vehicle
  truck-26 - vehicle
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
  package-429 - package
  package-430 - package
  package-431 - package
  package-432 - package
  package-433 - package
  package-434 - package
  package-435 - package
  package-436 - package
  package-437 - package
  package-438 - package
  package-439 - package
  package-440 - package
  package-441 - package
  package-442 - package
  package-443 - package
  package-444 - package
  package-445 - package
  package-446 - package
  package-447 - package
  package-448 - package
  package-449 - package
  package-450 - package
  package-451 - package
  package-452 - package
  package-453 - package
  package-454 - package
  package-455 - package
  package-456 - package
  package-457 - package
  package-458 - package
  package-459 - package
  package-460 - package
  package-461 - package
  package-462 - package
  package-463 - package
  package-464 - package
  package-465 - package
  package-466 - package
  package-467 - package
  package-468 - package
  package-469 - package
  package-470 - package
  package-471 - package
  package-472 - package
  package-473 - package
  package-474 - package
  package-475 - package
  package-476 - package
  package-477 - package
  package-478 - package
  package-479 - package
  package-480 - package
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
  ; 2380,1104 -> 2254,1109
  (road city-loc-12 city-loc-11)
  (= (road-length city-loc-12 city-loc-11) 13)
  ; 2254,1109 -> 2380,1104
  (road city-loc-11 city-loc-12)
  (= (road-length city-loc-11 city-loc-12) 13)
  ; 611,3118 -> 783,3033
  (road city-loc-19 city-loc-13)
  (= (road-length city-loc-19 city-loc-13) 20)
  ; 783,3033 -> 611,3118
  (road city-loc-13 city-loc-19)
  (= (road-length city-loc-13 city-loc-19) 20)
  ; 611,3118 -> 453,3116
  (road city-loc-19 city-loc-17)
  (= (road-length city-loc-19 city-loc-17) 16)
  ; 453,3116 -> 611,3118
  (road city-loc-17 city-loc-19)
  (= (road-length city-loc-17 city-loc-19) 16)
  ; 1025,2311 -> 1007,2169
  (road city-loc-30 city-loc-28)
  (= (road-length city-loc-30 city-loc-28) 15)
  ; 1007,2169 -> 1025,2311
  (road city-loc-28 city-loc-30)
  (= (road-length city-loc-28 city-loc-30) 15)
  ; 2166,87 -> 2285,88
  (road city-loc-32 city-loc-9)
  (= (road-length city-loc-32 city-loc-9) 12)
  ; 2285,88 -> 2166,87
  (road city-loc-9 city-loc-32)
  (= (road-length city-loc-9 city-loc-32) 12)
  ; 2898,1839 -> 2755,1738
  (road city-loc-33 city-loc-16)
  (= (road-length city-loc-33 city-loc-16) 18)
  ; 2755,1738 -> 2898,1839
  (road city-loc-16 city-loc-33)
  (= (road-length city-loc-16 city-loc-33) 18)
  ; 2898,1839 -> 3030,1887
  (road city-loc-33 city-loc-26)
  (= (road-length city-loc-33 city-loc-26) 14)
  ; 3030,1887 -> 2898,1839
  (road city-loc-26 city-loc-33)
  (= (road-length city-loc-26 city-loc-33) 14)
  ; 1005,1163 -> 994,980
  (road city-loc-38 city-loc-20)
  (= (road-length city-loc-38 city-loc-20) 19)
  ; 994,980 -> 1005,1163
  (road city-loc-20 city-loc-38)
  (= (road-length city-loc-20 city-loc-38) 19)
  ; 2437,2993 -> 2559,3111
  (road city-loc-39 city-loc-23)
  (= (road-length city-loc-39 city-loc-23) 17)
  ; 2559,3111 -> 2437,2993
  (road city-loc-23 city-loc-39)
  (= (road-length city-loc-23 city-loc-39) 17)
  ; 1835,994 -> 1941,1107
  (road city-loc-40 city-loc-2)
  (= (road-length city-loc-40 city-loc-2) 16)
  ; 1941,1107 -> 1835,994
  (road city-loc-2 city-loc-40)
  (= (road-length city-loc-2 city-loc-40) 16)
  ; 2865,1712 -> 2755,1738
  (road city-loc-47 city-loc-16)
  (= (road-length city-loc-47 city-loc-16) 12)
  ; 2755,1738 -> 2865,1712
  (road city-loc-16 city-loc-47)
  (= (road-length city-loc-16 city-loc-47) 12)
  ; 2865,1712 -> 2898,1839
  (road city-loc-47 city-loc-33)
  (= (road-length city-loc-47 city-loc-33) 14)
  ; 2898,1839 -> 2865,1712
  (road city-loc-33 city-loc-47)
  (= (road-length city-loc-33 city-loc-47) 14)
  ; 1256,1520 -> 1378,1401
  (road city-loc-48 city-loc-18)
  (= (road-length city-loc-48 city-loc-18) 17)
  ; 1378,1401 -> 1256,1520
  (road city-loc-18 city-loc-48)
  (= (road-length city-loc-18 city-loc-48) 17)
  ; 1601,625 -> 1638,464
  (road city-loc-49 city-loc-10)
  (= (road-length city-loc-49 city-loc-10) 17)
  ; 1638,464 -> 1601,625
  (road city-loc-10 city-loc-49)
  (= (road-length city-loc-10 city-loc-49) 17)
  ; 1625,2669 -> 1522,2646
  (road city-loc-52 city-loc-7)
  (= (road-length city-loc-52 city-loc-7) 11)
  ; 1522,2646 -> 1625,2669
  (road city-loc-7 city-loc-52)
  (= (road-length city-loc-7 city-loc-52) 11)
  ; 3316,1814 -> 3270,1967
  (road city-loc-55 city-loc-35)
  (= (road-length city-loc-55 city-loc-35) 16)
  ; 3270,1967 -> 3316,1814
  (road city-loc-35 city-loc-55)
  (= (road-length city-loc-35 city-loc-55) 16)
  ; 2228,992 -> 2254,1109
  (road city-loc-63 city-loc-11)
  (= (road-length city-loc-63 city-loc-11) 12)
  ; 2254,1109 -> 2228,992
  (road city-loc-11 city-loc-63)
  (= (road-length city-loc-11 city-loc-63) 12)
  ; 2228,992 -> 2380,1104
  (road city-loc-63 city-loc-12)
  (= (road-length city-loc-63 city-loc-12) 19)
  ; 2380,1104 -> 2228,992
  (road city-loc-12 city-loc-63)
  (= (road-length city-loc-12 city-loc-63) 19)
  ; 2464,344 -> 2297,341
  (road city-loc-67 city-loc-41)
  (= (road-length city-loc-67 city-loc-41) 17)
  ; 2297,341 -> 2464,344
  (road city-loc-41 city-loc-67)
  (= (road-length city-loc-41 city-loc-67) 17)
  ; 136,2679 -> 307,2734
  (road city-loc-71 city-loc-4)
  (= (road-length city-loc-71 city-loc-4) 18)
  ; 307,2734 -> 136,2679
  (road city-loc-4 city-loc-71)
  (= (road-length city-loc-4 city-loc-71) 18)
  ; 2560,2651 -> 2420,2517
  (road city-loc-72 city-loc-8)
  (= (road-length city-loc-72 city-loc-8) 20)
  ; 2420,2517 -> 2560,2651
  (road city-loc-8 city-loc-72)
  (= (road-length city-loc-8 city-loc-72) 20)
  ; 509,180 -> 662,98
  (road city-loc-73 city-loc-29)
  (= (road-length city-loc-73 city-loc-29) 18)
  ; 662,98 -> 509,180
  (road city-loc-29 city-loc-73)
  (= (road-length city-loc-29 city-loc-73) 18)
  ; 763,3166 -> 783,3033
  (road city-loc-74 city-loc-13)
  (= (road-length city-loc-74 city-loc-13) 14)
  ; 783,3033 -> 763,3166
  (road city-loc-13 city-loc-74)
  (= (road-length city-loc-13 city-loc-74) 14)
  ; 763,3166 -> 611,3118
  (road city-loc-74 city-loc-19)
  (= (road-length city-loc-74 city-loc-19) 16)
  ; 611,3118 -> 763,3166
  (road city-loc-19 city-loc-74)
  (= (road-length city-loc-19 city-loc-74) 16)
  ; 1137,907 -> 994,980
  (road city-loc-76 city-loc-20)
  (= (road-length city-loc-76 city-loc-20) 17)
  ; 994,980 -> 1137,907
  (road city-loc-20 city-loc-76)
  (= (road-length city-loc-20 city-loc-76) 17)
  ; 1137,907 -> 1271,978
  (road city-loc-76 city-loc-65)
  (= (road-length city-loc-76 city-loc-65) 16)
  ; 1271,978 -> 1137,907
  (road city-loc-65 city-loc-76)
  (= (road-length city-loc-65 city-loc-76) 16)
  ; 2592,779 -> 2766,699
  (road city-loc-78 city-loc-34)
  (= (road-length city-loc-78 city-loc-34) 20)
  ; 2766,699 -> 2592,779
  (road city-loc-34 city-loc-78)
  (= (road-length city-loc-34 city-loc-78) 20)
  ; 1934,1263 -> 1941,1107
  (road city-loc-81 city-loc-2)
  (= (road-length city-loc-81 city-loc-2) 16)
  ; 1941,1107 -> 1934,1263
  (road city-loc-2 city-loc-81)
  (= (road-length city-loc-2 city-loc-81) 16)
  ; 1934,1263 -> 1997,1341
  (road city-loc-81 city-loc-61)
  (= (road-length city-loc-81 city-loc-61) 10)
  ; 1997,1341 -> 1934,1263
  (road city-loc-61 city-loc-81)
  (= (road-length city-loc-61 city-loc-81) 10)
  ; 2885,2999 -> 2826,2814
  (road city-loc-82 city-loc-51)
  (= (road-length city-loc-82 city-loc-51) 20)
  ; 2826,2814 -> 2885,2999
  (road city-loc-51 city-loc-82)
  (= (road-length city-loc-51 city-loc-82) 20)
  ; 3100,2760 -> 3193,2857
  (road city-loc-83 city-loc-36)
  (= (road-length city-loc-83 city-loc-36) 14)
  ; 3193,2857 -> 3100,2760
  (road city-loc-36 city-loc-83)
  (= (road-length city-loc-36 city-loc-83) 14)
  ; 1077,2488 -> 1025,2311
  (road city-loc-84 city-loc-30)
  (= (road-length city-loc-84 city-loc-30) 19)
  ; 1025,2311 -> 1077,2488
  (road city-loc-30 city-loc-84)
  (= (road-length city-loc-30 city-loc-84) 19)
  ; 2980,238 -> 3139,145
  (road city-loc-85 city-loc-15)
  (= (road-length city-loc-85 city-loc-15) 19)
  ; 3139,145 -> 2980,238
  (road city-loc-15 city-loc-85)
  (= (road-length city-loc-15 city-loc-85) 19)
  ; 1217,1415 -> 1378,1401
  (road city-loc-86 city-loc-18)
  (= (road-length city-loc-86 city-loc-18) 17)
  ; 1378,1401 -> 1217,1415
  (road city-loc-18 city-loc-86)
  (= (road-length city-loc-18 city-loc-86) 17)
  ; 1217,1415 -> 1256,1520
  (road city-loc-86 city-loc-48)
  (= (road-length city-loc-86 city-loc-48) 12)
  ; 1256,1520 -> 1217,1415
  (road city-loc-48 city-loc-86)
  (= (road-length city-loc-48 city-loc-86) 12)
  ; 1896,377 -> 1881,265
  (road city-loc-88 city-loc-62)
  (= (road-length city-loc-88 city-loc-62) 12)
  ; 1881,265 -> 1896,377
  (road city-loc-62 city-loc-88)
  (= (road-length city-loc-62 city-loc-88) 12)
  ; 2730,2146 -> 2688,1960
  (road city-loc-90 city-loc-43)
  (= (road-length city-loc-90 city-loc-43) 20)
  ; 2688,1960 -> 2730,2146
  (road city-loc-43 city-loc-90)
  (= (road-length city-loc-43 city-loc-90) 20)
  ; 1482,370 -> 1638,464
  (road city-loc-94 city-loc-10)
  (= (road-length city-loc-94 city-loc-10) 19)
  ; 1638,464 -> 1482,370
  (road city-loc-10 city-loc-94)
  (= (road-length city-loc-10 city-loc-94) 19)
  ; 974,3053 -> 783,3033
  (road city-loc-95 city-loc-13)
  (= (road-length city-loc-95 city-loc-13) 20)
  ; 783,3033 -> 974,3053
  (road city-loc-13 city-loc-95)
  (= (road-length city-loc-13 city-loc-95) 20)
  ; 3333,2060 -> 3270,1967
  (road city-loc-100 city-loc-35)
  (= (road-length city-loc-100 city-loc-35) 12)
  ; 3270,1967 -> 3333,2060
  (road city-loc-35 city-loc-100)
  (= (road-length city-loc-35 city-loc-100) 12)
  ; 3333,2060 -> 3239,2200
  (road city-loc-100 city-loc-44)
  (= (road-length city-loc-100 city-loc-44) 17)
  ; 3239,2200 -> 3333,2060
  (road city-loc-44 city-loc-100)
  (= (road-length city-loc-44 city-loc-100) 17)
  ; 2314,1207 -> 2254,1109
  (road city-loc-101 city-loc-11)
  (= (road-length city-loc-101 city-loc-11) 12)
  ; 2254,1109 -> 2314,1207
  (road city-loc-11 city-loc-101)
  (= (road-length city-loc-11 city-loc-101) 12)
  ; 2314,1207 -> 2380,1104
  (road city-loc-101 city-loc-12)
  (= (road-length city-loc-101 city-loc-12) 13)
  ; 2380,1104 -> 2314,1207
  (road city-loc-12 city-loc-101)
  (= (road-length city-loc-12 city-loc-101) 13)
  ; 2314,1207 -> 2218,1375
  (road city-loc-101 city-loc-60)
  (= (road-length city-loc-101 city-loc-60) 20)
  ; 2218,1375 -> 2314,1207
  (road city-loc-60 city-loc-101)
  (= (road-length city-loc-60 city-loc-101) 20)
  ; 2719,801 -> 2766,699
  (road city-loc-104 city-loc-34)
  (= (road-length city-loc-104 city-loc-34) 12)
  ; 2766,699 -> 2719,801
  (road city-loc-34 city-loc-104)
  (= (road-length city-loc-34 city-loc-104) 12)
  ; 2719,801 -> 2592,779
  (road city-loc-104 city-loc-78)
  (= (road-length city-loc-104 city-loc-78) 13)
  ; 2592,779 -> 2719,801
  (road city-loc-78 city-loc-104)
  (= (road-length city-loc-78 city-loc-104) 13)
  ; 1907,3139 -> 1952,3287
  (road city-loc-108 city-loc-22)
  (= (road-length city-loc-108 city-loc-22) 16)
  ; 1952,3287 -> 1907,3139
  (road city-loc-22 city-loc-108)
  (= (road-length city-loc-22 city-loc-108) 16)
  ; 613,3224 -> 453,3116
  (road city-loc-109 city-loc-17)
  (= (road-length city-loc-109 city-loc-17) 20)
  ; 453,3116 -> 613,3224
  (road city-loc-17 city-loc-109)
  (= (road-length city-loc-17 city-loc-109) 20)
  ; 613,3224 -> 611,3118
  (road city-loc-109 city-loc-19)
  (= (road-length city-loc-109 city-loc-19) 11)
  ; 611,3118 -> 613,3224
  (road city-loc-19 city-loc-109)
  (= (road-length city-loc-19 city-loc-109) 11)
  ; 613,3224 -> 763,3166
  (road city-loc-109 city-loc-74)
  (= (road-length city-loc-109 city-loc-74) 17)
  ; 763,3166 -> 613,3224
  (road city-loc-74 city-loc-109)
  (= (road-length city-loc-74 city-loc-109) 17)
  ; 2040,113 -> 2166,87
  (road city-loc-111 city-loc-32)
  (= (road-length city-loc-111 city-loc-32) 13)
  ; 2166,87 -> 2040,113
  (road city-loc-32 city-loc-111)
  (= (road-length city-loc-32 city-loc-111) 13)
  ; 1891,2848 -> 1991,2741
  (road city-loc-113 city-loc-50)
  (= (road-length city-loc-113 city-loc-50) 15)
  ; 1991,2741 -> 1891,2848
  (road city-loc-50 city-loc-113)
  (= (road-length city-loc-50 city-loc-113) 15)
  ; 1891,2848 -> 1762,2915
  (road city-loc-113 city-loc-69)
  (= (road-length city-loc-113 city-loc-69) 15)
  ; 1762,2915 -> 1891,2848
  (road city-loc-69 city-loc-113)
  (= (road-length city-loc-69 city-loc-113) 15)
  ; 1305,580 -> 1198,631
  (road city-loc-117 city-loc-80)
  (= (road-length city-loc-117 city-loc-80) 12)
  ; 1198,631 -> 1305,580
  (road city-loc-80 city-loc-117)
  (= (road-length city-loc-80 city-loc-117) 12)
  ; 2794,2456 -> 2978,2392
  (road city-loc-118 city-loc-70)
  (= (road-length city-loc-118 city-loc-70) 20)
  ; 2978,2392 -> 2794,2456
  (road city-loc-70 city-loc-118)
  (= (road-length city-loc-70 city-loc-118) 20)
  ; 2565,1919 -> 2688,1960
  (road city-loc-119 city-loc-43)
  (= (road-length city-loc-119 city-loc-43) 13)
  ; 2688,1960 -> 2565,1919
  (road city-loc-43 city-loc-119)
  (= (road-length city-loc-43 city-loc-119) 13)
  ; 276,1857 -> 368,1728
  (road city-loc-122 city-loc-106)
  (= (road-length city-loc-122 city-loc-106) 16)
  ; 368,1728 -> 276,1857
  (road city-loc-106 city-loc-122)
  (= (road-length city-loc-106 city-loc-122) 16)
  ; 2374,2831 -> 2437,2993
  (road city-loc-123 city-loc-39)
  (= (road-length city-loc-123 city-loc-39) 18)
  ; 2437,2993 -> 2374,2831
  (road city-loc-39 city-loc-123)
  (= (road-length city-loc-39 city-loc-123) 18)
  ; 793,2874 -> 733,2703
  (road city-loc-124 city-loc-5)
  (= (road-length city-loc-124 city-loc-5) 19)
  ; 733,2703 -> 793,2874
  (road city-loc-5 city-loc-124)
  (= (road-length city-loc-5 city-loc-124) 19)
  ; 793,2874 -> 783,3033
  (road city-loc-124 city-loc-13)
  (= (road-length city-loc-124 city-loc-13) 16)
  ; 783,3033 -> 793,2874
  (road city-loc-13 city-loc-124)
  (= (road-length city-loc-13 city-loc-124) 16)
  ; 1,1816 -> 114,1662
  (road city-loc-125 city-loc-75)
  (= (road-length city-loc-125 city-loc-75) 20)
  ; 114,1662 -> 1,1816
  (road city-loc-75 city-loc-125)
  (= (road-length city-loc-75 city-loc-125) 20)
  ; 2311,481 -> 2297,341
  (road city-loc-127 city-loc-41)
  (= (road-length city-loc-127 city-loc-41) 15)
  ; 2297,341 -> 2311,481
  (road city-loc-41 city-loc-127)
  (= (road-length city-loc-41 city-loc-127) 15)
  ; 3371,1131 -> 3273,1193
  (road city-loc-128 city-loc-96)
  (= (road-length city-loc-128 city-loc-96) 12)
  ; 3273,1193 -> 3371,1131
  (road city-loc-96 city-loc-128)
  (= (road-length city-loc-96 city-loc-128) 12)
  ; 234,2881 -> 307,2734
  (road city-loc-129 city-loc-4)
  (= (road-length city-loc-129 city-loc-4) 17)
  ; 307,2734 -> 234,2881
  (road city-loc-4 city-loc-129)
  (= (road-length city-loc-4 city-loc-129) 17)
  ; 2313,1532 -> 2218,1375
  (road city-loc-130 city-loc-60)
  (= (road-length city-loc-130 city-loc-60) 19)
  ; 2218,1375 -> 2313,1532
  (road city-loc-60 city-loc-130)
  (= (road-length city-loc-60 city-loc-130) 19)
  ; 2689,2850 -> 2826,2814
  (road city-loc-131 city-loc-51)
  (= (road-length city-loc-131 city-loc-51) 15)
  ; 2826,2814 -> 2689,2850
  (road city-loc-51 city-loc-131)
  (= (road-length city-loc-51 city-loc-131) 15)
  ; 514,334 -> 509,180
  (road city-loc-133 city-loc-73)
  (= (road-length city-loc-133 city-loc-73) 16)
  ; 509,180 -> 514,334
  (road city-loc-73 city-loc-133)
  (= (road-length city-loc-73 city-loc-133) 16)
  ; 1651,1920 -> 1680,1817
  (road city-loc-136 city-loc-112)
  (= (road-length city-loc-136 city-loc-112) 11)
  ; 1680,1817 -> 1651,1920
  (road city-loc-112 city-loc-136)
  (= (road-length city-loc-112 city-loc-136) 11)
  ; 305,797 -> 229,866
  (road city-loc-138 city-loc-66)
  (= (road-length city-loc-138 city-loc-66) 11)
  ; 229,866 -> 305,797
  (road city-loc-66 city-loc-138)
  (= (road-length city-loc-66 city-loc-138) 11)
  ; 865,2284 -> 1007,2169
  (road city-loc-139 city-loc-28)
  (= (road-length city-loc-139 city-loc-28) 19)
  ; 1007,2169 -> 865,2284
  (road city-loc-28 city-loc-139)
  (= (road-length city-loc-28 city-loc-139) 19)
  ; 865,2284 -> 1025,2311
  (road city-loc-139 city-loc-30)
  (= (road-length city-loc-139 city-loc-30) 17)
  ; 1025,2311 -> 865,2284
  (road city-loc-30 city-loc-139)
  (= (road-length city-loc-30 city-loc-139) 17)
  ; 865,2284 -> 705,2223
  (road city-loc-139 city-loc-45)
  (= (road-length city-loc-139 city-loc-45) 18)
  ; 705,2223 -> 865,2284
  (road city-loc-45 city-loc-139)
  (= (road-length city-loc-45 city-loc-139) 18)
  ; 1866,1737 -> 1973,1660
  (road city-loc-140 city-loc-1)
  (= (road-length city-loc-140 city-loc-1) 14)
  ; 1973,1660 -> 1866,1737
  (road city-loc-1 city-loc-140)
  (= (road-length city-loc-1 city-loc-140) 14)
  ; 2516,2869 -> 2437,2993
  (road city-loc-141 city-loc-39)
  (= (road-length city-loc-141 city-loc-39) 15)
  ; 2437,2993 -> 2516,2869
  (road city-loc-39 city-loc-141)
  (= (road-length city-loc-39 city-loc-141) 15)
  ; 2516,2869 -> 2374,2831
  (road city-loc-141 city-loc-123)
  (= (road-length city-loc-141 city-loc-123) 15)
  ; 2374,2831 -> 2516,2869
  (road city-loc-123 city-loc-141)
  (= (road-length city-loc-123 city-loc-141) 15)
  ; 2516,2869 -> 2689,2850
  (road city-loc-141 city-loc-131)
  (= (road-length city-loc-141 city-loc-131) 18)
  ; 2689,2850 -> 2516,2869
  (road city-loc-131 city-loc-141)
  (= (road-length city-loc-131 city-loc-141) 18)
  ; 252,629 -> 305,797
  (road city-loc-143 city-loc-138)
  (= (road-length city-loc-143 city-loc-138) 18)
  ; 305,797 -> 252,629
  (road city-loc-138 city-loc-143)
  (= (road-length city-loc-138 city-loc-143) 18)
  ; 418,778 -> 305,797
  (road city-loc-144 city-loc-138)
  (= (road-length city-loc-144 city-loc-138) 12)
  ; 305,797 -> 418,778
  (road city-loc-138 city-loc-144)
  (= (road-length city-loc-138 city-loc-144) 12)
  ; 2188,656 -> 2304,708
  (road city-loc-145 city-loc-132)
  (= (road-length city-loc-145 city-loc-132) 13)
  ; 2304,708 -> 2188,656
  (road city-loc-132 city-loc-145)
  (= (road-length city-loc-132 city-loc-145) 13)
  ; 1063,1332 -> 1005,1163
  (road city-loc-146 city-loc-38)
  (= (road-length city-loc-146 city-loc-38) 18)
  ; 1005,1163 -> 1063,1332
  (road city-loc-38 city-loc-146)
  (= (road-length city-loc-38 city-loc-146) 18)
  ; 1063,1332 -> 1217,1415
  (road city-loc-146 city-loc-86)
  (= (road-length city-loc-146 city-loc-86) 18)
  ; 1217,1415 -> 1063,1332
  (road city-loc-86 city-loc-146)
  (= (road-length city-loc-86 city-loc-146) 18)
  ; 1063,1332 -> 920,1424
  (road city-loc-146 city-loc-134)
  (= (road-length city-loc-146 city-loc-134) 17)
  ; 920,1424 -> 1063,1332
  (road city-loc-134 city-loc-146)
  (= (road-length city-loc-134 city-loc-146) 17)
  ; 1283,787 -> 1271,978
  (road city-loc-147 city-loc-65)
  (= (road-length city-loc-147 city-loc-65) 20)
  ; 1271,978 -> 1283,787
  (road city-loc-65 city-loc-147)
  (= (road-length city-loc-65 city-loc-147) 20)
  ; 1283,787 -> 1137,907
  (road city-loc-147 city-loc-76)
  (= (road-length city-loc-147 city-loc-76) 19)
  ; 1137,907 -> 1283,787
  (road city-loc-76 city-loc-147)
  (= (road-length city-loc-76 city-loc-147) 19)
  ; 1283,787 -> 1198,631
  (road city-loc-147 city-loc-80)
  (= (road-length city-loc-147 city-loc-80) 18)
  ; 1198,631 -> 1283,787
  (road city-loc-80 city-loc-147)
  (= (road-length city-loc-80 city-loc-147) 18)
  ; 987,2416 -> 1025,2311
  (road city-loc-148 city-loc-30)
  (= (road-length city-loc-148 city-loc-30) 12)
  ; 1025,2311 -> 987,2416
  (road city-loc-30 city-loc-148)
  (= (road-length city-loc-30 city-loc-148) 12)
  ; 987,2416 -> 1077,2488
  (road city-loc-148 city-loc-84)
  (= (road-length city-loc-148 city-loc-84) 12)
  ; 1077,2488 -> 987,2416
  (road city-loc-84 city-loc-148)
  (= (road-length city-loc-84 city-loc-148) 12)
  ; 987,2416 -> 865,2284
  (road city-loc-148 city-loc-139)
  (= (road-length city-loc-148 city-loc-139) 18)
  ; 865,2284 -> 987,2416
  (road city-loc-139 city-loc-148)
  (= (road-length city-loc-139 city-loc-148) 18)
  ; 2908,1334 -> 2984,1418
  (road city-loc-149 city-loc-42)
  (= (road-length city-loc-149 city-loc-42) 12)
  ; 2984,1418 -> 2908,1334
  (road city-loc-42 city-loc-149)
  (= (road-length city-loc-42 city-loc-149) 12)
  ; 2908,1334 -> 2877,1204
  (road city-loc-149 city-loc-97)
  (= (road-length city-loc-149 city-loc-97) 14)
  ; 2877,1204 -> 2908,1334
  (road city-loc-97 city-loc-149)
  (= (road-length city-loc-97 city-loc-149) 14)
  ; 1820,1172 -> 1941,1107
  (road city-loc-151 city-loc-2)
  (= (road-length city-loc-151 city-loc-2) 14)
  ; 1941,1107 -> 1820,1172
  (road city-loc-2 city-loc-151)
  (= (road-length city-loc-2 city-loc-151) 14)
  ; 1820,1172 -> 1835,994
  (road city-loc-151 city-loc-40)
  (= (road-length city-loc-151 city-loc-40) 18)
  ; 1835,994 -> 1820,1172
  (road city-loc-40 city-loc-151)
  (= (road-length city-loc-40 city-loc-151) 18)
  ; 1820,1172 -> 1934,1263
  (road city-loc-151 city-loc-81)
  (= (road-length city-loc-151 city-loc-81) 15)
  ; 1934,1263 -> 1820,1172
  (road city-loc-81 city-loc-151)
  (= (road-length city-loc-81 city-loc-151) 15)
  ; 885,903 -> 994,980
  (road city-loc-152 city-loc-20)
  (= (road-length city-loc-152 city-loc-20) 14)
  ; 994,980 -> 885,903
  (road city-loc-20 city-loc-152)
  (= (road-length city-loc-20 city-loc-152) 14)
  ; 3314,484 -> 3160,582
  (road city-loc-154 city-loc-37)
  (= (road-length city-loc-154 city-loc-37) 19)
  ; 3160,582 -> 3314,484
  (road city-loc-37 city-loc-154)
  (= (road-length city-loc-37 city-loc-154) 19)
  ; 2015,411 -> 1896,377
  (road city-loc-155 city-loc-88)
  (= (road-length city-loc-155 city-loc-88) 13)
  ; 1896,377 -> 2015,411
  (road city-loc-88 city-loc-155)
  (= (road-length city-loc-88 city-loc-155) 13)
  ; 1135,1092 -> 994,980
  (road city-loc-156 city-loc-20)
  (= (road-length city-loc-156 city-loc-20) 18)
  ; 994,980 -> 1135,1092
  (road city-loc-20 city-loc-156)
  (= (road-length city-loc-20 city-loc-156) 18)
  ; 1135,1092 -> 1005,1163
  (road city-loc-156 city-loc-38)
  (= (road-length city-loc-156 city-loc-38) 15)
  ; 1005,1163 -> 1135,1092
  (road city-loc-38 city-loc-156)
  (= (road-length city-loc-38 city-loc-156) 15)
  ; 1135,1092 -> 1271,978
  (road city-loc-156 city-loc-65)
  (= (road-length city-loc-156 city-loc-65) 18)
  ; 1271,978 -> 1135,1092
  (road city-loc-65 city-loc-156)
  (= (road-length city-loc-65 city-loc-156) 18)
  ; 1135,1092 -> 1137,907
  (road city-loc-156 city-loc-76)
  (= (road-length city-loc-156 city-loc-76) 19)
  ; 1137,907 -> 1135,1092
  (road city-loc-76 city-loc-156)
  (= (road-length city-loc-76 city-loc-156) 19)
  ; 1115,2790 -> 1250,2760
  (road city-loc-157 city-loc-46)
  (= (road-length city-loc-157 city-loc-46) 14)
  ; 1250,2760 -> 1115,2790
  (road city-loc-46 city-loc-157)
  (= (road-length city-loc-46 city-loc-157) 14)
  ; 1115,2790 -> 937,2729
  (road city-loc-157 city-loc-59)
  (= (road-length city-loc-157 city-loc-59) 19)
  ; 937,2729 -> 1115,2790
  (road city-loc-59 city-loc-157)
  (= (road-length city-loc-59 city-loc-157) 19)
  ; 1281,2602 -> 1250,2760
  (road city-loc-158 city-loc-46)
  (= (road-length city-loc-158 city-loc-46) 17)
  ; 1250,2760 -> 1281,2602
  (road city-loc-46 city-loc-158)
  (= (road-length city-loc-46 city-loc-158) 17)
  ; 1281,2602 -> 1385,2484
  (road city-loc-158 city-loc-121)
  (= (road-length city-loc-158 city-loc-121) 16)
  ; 1385,2484 -> 1281,2602
  (road city-loc-121 city-loc-158)
  (= (road-length city-loc-121 city-loc-158) 16)
  ; 1996,1444 -> 1997,1341
  (road city-loc-159 city-loc-61)
  (= (road-length city-loc-159 city-loc-61) 11)
  ; 1997,1341 -> 1996,1444
  (road city-loc-61 city-loc-159)
  (= (road-length city-loc-61 city-loc-159) 11)
  ; 1996,1444 -> 1934,1263
  (road city-loc-159 city-loc-81)
  (= (road-length city-loc-159 city-loc-81) 20)
  ; 1934,1263 -> 1996,1444
  (road city-loc-81 city-loc-159)
  (= (road-length city-loc-81 city-loc-159) 20)
  ; 3082,1518 -> 2984,1418
  (road city-loc-160 city-loc-42)
  (= (road-length city-loc-160 city-loc-42) 14)
  ; 2984,1418 -> 3082,1518
  (road city-loc-42 city-loc-160)
  (= (road-length city-loc-42 city-loc-160) 14)
  ; 2324,1677 -> 2313,1532
  (road city-loc-161 city-loc-130)
  (= (road-length city-loc-161 city-loc-130) 15)
  ; 2313,1532 -> 2324,1677
  (road city-loc-130 city-loc-161)
  (= (road-length city-loc-130 city-loc-161) 15)
  ; 1744,2330 -> 1883,2274
  (road city-loc-162 city-loc-6)
  (= (road-length city-loc-162 city-loc-6) 15)
  ; 1883,2274 -> 1744,2330
  (road city-loc-6 city-loc-162)
  (= (road-length city-loc-6 city-loc-162) 15)
  ; 1744,2330 -> 1661,2214
  (road city-loc-162 city-loc-98)
  (= (road-length city-loc-162 city-loc-98) 15)
  ; 1661,2214 -> 1744,2330
  (road city-loc-98 city-loc-162)
  (= (road-length city-loc-98 city-loc-162) 15)
  ; 2185,2025 -> 2316,1932
  (road city-loc-163 city-loc-14)
  (= (road-length city-loc-163 city-loc-14) 17)
  ; 2316,1932 -> 2185,2025
  (road city-loc-14 city-loc-163)
  (= (road-length city-loc-14 city-loc-163) 17)
  ; 1463,9 -> 1480,169
  (road city-loc-164 city-loc-92)
  (= (road-length city-loc-164 city-loc-92) 17)
  ; 1480,169 -> 1463,9
  (road city-loc-92 city-loc-164)
  (= (road-length city-loc-92 city-loc-164) 17)
  ; 1140,488 -> 1198,631
  (road city-loc-165 city-loc-80)
  (= (road-length city-loc-165 city-loc-80) 16)
  ; 1198,631 -> 1140,488
  (road city-loc-80 city-loc-165)
  (= (road-length city-loc-80 city-loc-165) 16)
  ; 1140,488 -> 1305,580
  (road city-loc-165 city-loc-117)
  (= (road-length city-loc-165 city-loc-117) 19)
  ; 1305,580 -> 1140,488
  (road city-loc-117 city-loc-165)
  (= (road-length city-loc-117 city-loc-165) 19)
  ; 2276,2780 -> 2374,2831
  (road city-loc-167 city-loc-123)
  (= (road-length city-loc-167 city-loc-123) 11)
  ; 2374,2831 -> 2276,2780
  (road city-loc-123 city-loc-167)
  (= (road-length city-loc-123 city-loc-167) 11)
  ; 2404,3163 -> 2559,3111
  (road city-loc-168 city-loc-23)
  (= (road-length city-loc-168 city-loc-23) 17)
  ; 2559,3111 -> 2404,3163
  (road city-loc-23 city-loc-168)
  (= (road-length city-loc-23 city-loc-168) 17)
  ; 2404,3163 -> 2437,2993
  (road city-loc-168 city-loc-39)
  (= (road-length city-loc-168 city-loc-39) 18)
  ; 2437,2993 -> 2404,3163
  (road city-loc-39 city-loc-168)
  (= (road-length city-loc-39 city-loc-168) 18)
  ; 1608,2477 -> 1522,2646
  (road city-loc-169 city-loc-7)
  (= (road-length city-loc-169 city-loc-7) 19)
  ; 1522,2646 -> 1608,2477
  (road city-loc-7 city-loc-169)
  (= (road-length city-loc-7 city-loc-169) 19)
  ; 1608,2477 -> 1625,2669
  (road city-loc-169 city-loc-52)
  (= (road-length city-loc-169 city-loc-52) 20)
  ; 1625,2669 -> 1608,2477
  (road city-loc-52 city-loc-169)
  (= (road-length city-loc-52 city-loc-169) 20)
  ; 2638,2730 -> 2560,2651
  (road city-loc-170 city-loc-72)
  (= (road-length city-loc-170 city-loc-72) 12)
  ; 2560,2651 -> 2638,2730
  (road city-loc-72 city-loc-170)
  (= (road-length city-loc-72 city-loc-170) 12)
  ; 2638,2730 -> 2689,2850
  (road city-loc-170 city-loc-131)
  (= (road-length city-loc-170 city-loc-131) 13)
  ; 2689,2850 -> 2638,2730
  (road city-loc-131 city-loc-170)
  (= (road-length city-loc-131 city-loc-170) 13)
  ; 2638,2730 -> 2516,2869
  (road city-loc-170 city-loc-141)
  (= (road-length city-loc-170 city-loc-141) 19)
  ; 2516,2869 -> 2638,2730
  (road city-loc-141 city-loc-170)
  (= (road-length city-loc-141 city-loc-170) 19)
  ; 2474,1791 -> 2565,1919
  (road city-loc-171 city-loc-119)
  (= (road-length city-loc-171 city-loc-119) 16)
  ; 2565,1919 -> 2474,1791
  (road city-loc-119 city-loc-171)
  (= (road-length city-loc-119 city-loc-171) 16)
  ; 2474,1791 -> 2324,1677
  (road city-loc-171 city-loc-161)
  (= (road-length city-loc-171 city-loc-161) 19)
  ; 2324,1677 -> 2474,1791
  (road city-loc-161 city-loc-171)
  (= (road-length city-loc-161 city-loc-171) 19)
  ; 2985,2618 -> 3100,2760
  (road city-loc-172 city-loc-83)
  (= (road-length city-loc-172 city-loc-83) 19)
  ; 3100,2760 -> 2985,2618
  (road city-loc-83 city-loc-172)
  (= (road-length city-loc-83 city-loc-172) 19)
  ; 791,471 -> 892,638
  (road city-loc-174 city-loc-53)
  (= (road-length city-loc-174 city-loc-53) 20)
  ; 892,638 -> 791,471
  (road city-loc-53 city-loc-174)
  (= (road-length city-loc-53 city-loc-174) 20)
  ; 2759,2968 -> 2826,2814
  (road city-loc-176 city-loc-51)
  (= (road-length city-loc-176 city-loc-51) 17)
  ; 2826,2814 -> 2759,2968
  (road city-loc-51 city-loc-176)
  (= (road-length city-loc-51 city-loc-176) 17)
  ; 2759,2968 -> 2885,2999
  (road city-loc-176 city-loc-82)
  (= (road-length city-loc-176 city-loc-82) 13)
  ; 2885,2999 -> 2759,2968
  (road city-loc-82 city-loc-176)
  (= (road-length city-loc-82 city-loc-176) 13)
  ; 2759,2968 -> 2689,2850
  (road city-loc-176 city-loc-131)
  (= (road-length city-loc-176 city-loc-131) 14)
  ; 2689,2850 -> 2759,2968
  (road city-loc-131 city-loc-176)
  (= (road-length city-loc-131 city-loc-176) 14)
  ; 2362,823 -> 2304,708
  (road city-loc-177 city-loc-132)
  (= (road-length city-loc-177 city-loc-132) 13)
  ; 2304,708 -> 2362,823
  (road city-loc-132 city-loc-177)
  (= (road-length city-loc-132 city-loc-177) 13)
  ; 513,886 -> 616,721
  (road city-loc-178 city-loc-105)
  (= (road-length city-loc-178 city-loc-105) 20)
  ; 616,721 -> 513,886
  (road city-loc-105 city-loc-178)
  (= (road-length city-loc-105 city-loc-178) 20)
  ; 513,886 -> 418,778
  (road city-loc-178 city-loc-144)
  (= (road-length city-loc-178 city-loc-144) 15)
  ; 418,778 -> 513,886
  (road city-loc-144 city-loc-178)
  (= (road-length city-loc-144 city-loc-178) 15)
  ; 3110,438 -> 3160,582
  (road city-loc-179 city-loc-37)
  (= (road-length city-loc-179 city-loc-37) 16)
  ; 3160,582 -> 3110,438
  (road city-loc-37 city-loc-179)
  (= (road-length city-loc-37 city-loc-179) 16)
  ; 3105,2120 -> 3239,2200
  (road city-loc-180 city-loc-44)
  (= (road-length city-loc-180 city-loc-44) 16)
  ; 3239,2200 -> 3105,2120
  (road city-loc-44 city-loc-180)
  (= (road-length city-loc-44 city-loc-180) 16)
  ; 3105,2120 -> 2934,2071
  (road city-loc-180 city-loc-175)
  (= (road-length city-loc-180 city-loc-175) 18)
  ; 2934,2071 -> 3105,2120
  (road city-loc-175 city-loc-180)
  (= (road-length city-loc-175 city-loc-180) 18)
  ; 1422,1843 -> 1364,1958
  (road city-loc-181 city-loc-115)
  (= (road-length city-loc-181 city-loc-115) 13)
  ; 1364,1958 -> 1422,1843
  (road city-loc-115 city-loc-181)
  (= (road-length city-loc-115 city-loc-181) 13)
  ; 3232,3007 -> 3193,2857
  (road city-loc-182 city-loc-36)
  (= (road-length city-loc-182 city-loc-36) 16)
  ; 3193,2857 -> 3232,3007
  (road city-loc-36 city-loc-182)
  (= (road-length city-loc-36 city-loc-182) 16)
  ; 1904,2401 -> 1883,2274
  (road city-loc-183 city-loc-6)
  (= (road-length city-loc-183 city-loc-6) 13)
  ; 1883,2274 -> 1904,2401
  (road city-loc-6 city-loc-183)
  (= (road-length city-loc-6 city-loc-183) 13)
  ; 1904,2401 -> 1936,2538
  (road city-loc-183 city-loc-24)
  (= (road-length city-loc-183 city-loc-24) 15)
  ; 1936,2538 -> 1904,2401
  (road city-loc-24 city-loc-183)
  (= (road-length city-loc-24 city-loc-183) 15)
  ; 1904,2401 -> 1744,2330
  (road city-loc-183 city-loc-162)
  (= (road-length city-loc-183 city-loc-162) 18)
  ; 1744,2330 -> 1904,2401
  (road city-loc-162 city-loc-183)
  (= (road-length city-loc-162 city-loc-183) 18)
  ; 1975,883 -> 1835,994
  (road city-loc-184 city-loc-40)
  (= (road-length city-loc-184 city-loc-40) 18)
  ; 1835,994 -> 1975,883
  (road city-loc-40 city-loc-184)
  (= (road-length city-loc-40 city-loc-184) 18)
  ; 2242,1774 -> 2316,1932
  (road city-loc-185 city-loc-14)
  (= (road-length city-loc-185 city-loc-14) 18)
  ; 2316,1932 -> 2242,1774
  (road city-loc-14 city-loc-185)
  (= (road-length city-loc-14 city-loc-185) 18)
  ; 2242,1774 -> 2324,1677
  (road city-loc-185 city-loc-161)
  (= (road-length city-loc-185 city-loc-161) 13)
  ; 2324,1677 -> 2242,1774
  (road city-loc-161 city-loc-185)
  (= (road-length city-loc-161 city-loc-185) 13)
  ; 1658,3007 -> 1762,2915
  (road city-loc-186 city-loc-69)
  (= (road-length city-loc-186 city-loc-69) 14)
  ; 1762,2915 -> 1658,3007
  (road city-loc-69 city-loc-186)
  (= (road-length city-loc-69 city-loc-186) 14)
  ; 2144,2857 -> 1991,2741
  (road city-loc-187 city-loc-50)
  (= (road-length city-loc-187 city-loc-50) 20)
  ; 1991,2741 -> 2144,2857
  (road city-loc-50 city-loc-187)
  (= (road-length city-loc-50 city-loc-187) 20)
  ; 2144,2857 -> 2276,2780
  (road city-loc-187 city-loc-167)
  (= (road-length city-loc-187 city-loc-167) 16)
  ; 2276,2780 -> 2144,2857
  (road city-loc-167 city-loc-187)
  (= (road-length city-loc-167 city-loc-187) 16)
  ; 1394,2917 -> 1497,2871
  (road city-loc-189 city-loc-31)
  (= (road-length city-loc-189 city-loc-31) 12)
  ; 1497,2871 -> 1394,2917
  (road city-loc-31 city-loc-189)
  (= (road-length city-loc-31 city-loc-189) 12)
  ; 1519,1729 -> 1680,1817
  (road city-loc-190 city-loc-112)
  (= (road-length city-loc-190 city-loc-112) 19)
  ; 1680,1817 -> 1519,1729
  (road city-loc-112 city-loc-190)
  (= (road-length city-loc-112 city-loc-190) 19)
  ; 1519,1729 -> 1422,1843
  (road city-loc-190 city-loc-181)
  (= (road-length city-loc-190 city-loc-181) 15)
  ; 1422,1843 -> 1519,1729
  (road city-loc-181 city-loc-190)
  (= (road-length city-loc-181 city-loc-190) 15)
  ; 1330,3374 -> 1513,3306
  (road city-loc-191 city-loc-188)
  (= (road-length city-loc-191 city-loc-188) 20)
  ; 1513,3306 -> 1330,3374
  (road city-loc-188 city-loc-191)
  (= (road-length city-loc-188 city-loc-191) 20)
  ; 1846,127 -> 1881,265
  (road city-loc-192 city-loc-62)
  (= (road-length city-loc-192 city-loc-62) 15)
  ; 1881,265 -> 1846,127
  (road city-loc-62 city-loc-192)
  (= (road-length city-loc-62 city-loc-192) 15)
  ; 1846,127 -> 2040,113
  (road city-loc-192 city-loc-111)
  (= (road-length city-loc-192 city-loc-111) 20)
  ; 2040,113 -> 1846,127
  (road city-loc-111 city-loc-192)
  (= (road-length city-loc-111 city-loc-192) 20)
  ; 542,1557 -> 710,1605
  (road city-loc-193 city-loc-3)
  (= (road-length city-loc-193 city-loc-3) 18)
  ; 710,1605 -> 542,1557
  (road city-loc-3 city-loc-193)
  (= (road-length city-loc-3 city-loc-193) 18)
  ; 542,1557 -> 403,1525
  (road city-loc-193 city-loc-91)
  (= (road-length city-loc-193 city-loc-91) 15)
  ; 403,1525 -> 542,1557
  (road city-loc-91 city-loc-193)
  (= (road-length city-loc-91 city-loc-193) 15)
  ; 542,1557 -> 601,1413
  (road city-loc-193 city-loc-135)
  (= (road-length city-loc-193 city-loc-135) 16)
  ; 601,1413 -> 542,1557
  (road city-loc-135 city-loc-193)
  (= (road-length city-loc-135 city-loc-193) 16)
  ; 3226,1725 -> 3316,1814
  (road city-loc-194 city-loc-55)
  (= (road-length city-loc-194 city-loc-55) 13)
  ; 3316,1814 -> 3226,1725
  (road city-loc-55 city-loc-194)
  (= (road-length city-loc-55 city-loc-194) 13)
  ; 1139,1627 -> 963,1670
  (road city-loc-196 city-loc-25)
  (= (road-length city-loc-196 city-loc-25) 19)
  ; 963,1670 -> 1139,1627
  (road city-loc-25 city-loc-196)
  (= (road-length city-loc-25 city-loc-196) 19)
  ; 1139,1627 -> 1256,1520
  (road city-loc-196 city-loc-48)
  (= (road-length city-loc-196 city-loc-48) 16)
  ; 1256,1520 -> 1139,1627
  (road city-loc-48 city-loc-196)
  (= (road-length city-loc-48 city-loc-196) 16)
  ; 1288,1887 -> 1142,1965
  (road city-loc-197 city-loc-87)
  (= (road-length city-loc-197 city-loc-87) 17)
  ; 1142,1965 -> 1288,1887
  (road city-loc-87 city-loc-197)
  (= (road-length city-loc-87 city-loc-197) 17)
  ; 1288,1887 -> 1364,1958
  (road city-loc-197 city-loc-115)
  (= (road-length city-loc-197 city-loc-115) 11)
  ; 1364,1958 -> 1288,1887
  (road city-loc-115 city-loc-197)
  (= (road-length city-loc-115 city-loc-197) 11)
  ; 1288,1887 -> 1422,1843
  (road city-loc-197 city-loc-181)
  (= (road-length city-loc-197 city-loc-181) 15)
  ; 1422,1843 -> 1288,1887
  (road city-loc-181 city-loc-197)
  (= (road-length city-loc-181 city-loc-197) 15)
  ; 1960,40 -> 2040,113
  (road city-loc-198 city-loc-111)
  (= (road-length city-loc-198 city-loc-111) 11)
  ; 2040,113 -> 1960,40
  (road city-loc-111 city-loc-198)
  (= (road-length city-loc-111 city-loc-198) 11)
  ; 1960,40 -> 1846,127
  (road city-loc-198 city-loc-192)
  (= (road-length city-loc-198 city-loc-192) 15)
  ; 1846,127 -> 1960,40
  (road city-loc-192 city-loc-198)
  (= (road-length city-loc-192 city-loc-198) 15)
  ; 1171,1290 -> 1217,1415
  (road city-loc-200 city-loc-86)
  (= (road-length city-loc-200 city-loc-86) 14)
  ; 1217,1415 -> 1171,1290
  (road city-loc-86 city-loc-200)
  (= (road-length city-loc-86 city-loc-200) 14)
  ; 1171,1290 -> 1063,1332
  (road city-loc-200 city-loc-146)
  (= (road-length city-loc-200 city-loc-146) 12)
  ; 1063,1332 -> 1171,1290
  (road city-loc-146 city-loc-200)
  (= (road-length city-loc-146 city-loc-200) 12)
  ; 2457,1577 -> 2313,1532
  (road city-loc-201 city-loc-130)
  (= (road-length city-loc-201 city-loc-130) 16)
  ; 2313,1532 -> 2457,1577
  (road city-loc-130 city-loc-201)
  (= (road-length city-loc-130 city-loc-201) 16)
  ; 2457,1577 -> 2324,1677
  (road city-loc-201 city-loc-161)
  (= (road-length city-loc-201 city-loc-161) 17)
  ; 2324,1677 -> 2457,1577
  (road city-loc-161 city-loc-201)
  (= (road-length city-loc-161 city-loc-201) 17)
  ; 182,3007 -> 234,2881
  (road city-loc-204 city-loc-129)
  (= (road-length city-loc-204 city-loc-129) 14)
  ; 234,2881 -> 182,3007
  (road city-loc-129 city-loc-204)
  (= (road-length city-loc-129 city-loc-204) 14)
  ; 2052,646 -> 2188,656
  (road city-loc-205 city-loc-145)
  (= (road-length city-loc-205 city-loc-145) 14)
  ; 2188,656 -> 2052,646
  (road city-loc-145 city-loc-205)
  (= (road-length city-loc-145 city-loc-205) 14)
  ; 3263,2654 -> 3100,2760
  (road city-loc-206 city-loc-83)
  (= (road-length city-loc-206 city-loc-83) 20)
  ; 3100,2760 -> 3263,2654
  (road city-loc-83 city-loc-206)
  (= (road-length city-loc-83 city-loc-206) 20)
  ; 2596,2558 -> 2420,2517
  (road city-loc-207 city-loc-8)
  (= (road-length city-loc-207 city-loc-8) 19)
  ; 2420,2517 -> 2596,2558
  (road city-loc-8 city-loc-207)
  (= (road-length city-loc-8 city-loc-207) 19)
  ; 2596,2558 -> 2560,2651
  (road city-loc-207 city-loc-72)
  (= (road-length city-loc-207 city-loc-72) 10)
  ; 2560,2651 -> 2596,2558
  (road city-loc-72 city-loc-207)
  (= (road-length city-loc-72 city-loc-207) 10)
  ; 2596,2558 -> 2638,2730
  (road city-loc-207 city-loc-170)
  (= (road-length city-loc-207 city-loc-170) 18)
  ; 2638,2730 -> 2596,2558
  (road city-loc-170 city-loc-207)
  (= (road-length city-loc-170 city-loc-207) 18)
  ; 547,2127 -> 705,2223
  (road city-loc-208 city-loc-45)
  (= (road-length city-loc-208 city-loc-45) 19)
  ; 705,2223 -> 547,2127
  (road city-loc-45 city-loc-208)
  (= (road-length city-loc-45 city-loc-208) 19)
  ; 2930,2863 -> 2826,2814
  (road city-loc-209 city-loc-51)
  (= (road-length city-loc-209 city-loc-51) 12)
  ; 2826,2814 -> 2930,2863
  (road city-loc-51 city-loc-209)
  (= (road-length city-loc-51 city-loc-209) 12)
  ; 2930,2863 -> 2885,2999
  (road city-loc-209 city-loc-82)
  (= (road-length city-loc-209 city-loc-82) 15)
  ; 2885,2999 -> 2930,2863
  (road city-loc-82 city-loc-209)
  (= (road-length city-loc-82 city-loc-209) 15)
  ; 1413,524 -> 1482,370
  (road city-loc-211 city-loc-94)
  (= (road-length city-loc-211 city-loc-94) 17)
  ; 1482,370 -> 1413,524
  (road city-loc-94 city-loc-211)
  (= (road-length city-loc-94 city-loc-211) 17)
  ; 1413,524 -> 1305,580
  (road city-loc-211 city-loc-117)
  (= (road-length city-loc-211 city-loc-117) 13)
  ; 1305,580 -> 1413,524
  (road city-loc-117 city-loc-211)
  (= (road-length city-loc-117 city-loc-211) 13)
  ; 1202,2151 -> 1142,1965
  (road city-loc-213 city-loc-87)
  (= (road-length city-loc-213 city-loc-87) 20)
  ; 1142,1965 -> 1202,2151
  (road city-loc-87 city-loc-213)
  (= (road-length city-loc-87 city-loc-213) 20)
  ; 1202,2151 -> 1218,2263
  (road city-loc-213 city-loc-199)
  (= (road-length city-loc-213 city-loc-199) 12)
  ; 1218,2263 -> 1202,2151
  (road city-loc-199 city-loc-213)
  (= (road-length city-loc-199 city-loc-213) 12)
  ; 260,2362 -> 347,2521
  (road city-loc-214 city-loc-79)
  (= (road-length city-loc-214 city-loc-79) 19)
  ; 347,2521 -> 260,2362
  (road city-loc-79 city-loc-214)
  (= (road-length city-loc-79 city-loc-214) 19)
  ; 2634,901 -> 2592,779
  (road city-loc-215 city-loc-78)
  (= (road-length city-loc-215 city-loc-78) 13)
  ; 2592,779 -> 2634,901
  (road city-loc-78 city-loc-215)
  (= (road-length city-loc-78 city-loc-215) 13)
  ; 2634,901 -> 2719,801
  (road city-loc-215 city-loc-104)
  (= (road-length city-loc-215 city-loc-104) 14)
  ; 2719,801 -> 2634,901
  (road city-loc-104 city-loc-215)
  (= (road-length city-loc-104 city-loc-215) 14)
  ; 3092,1192 -> 3273,1193
  (road city-loc-216 city-loc-96)
  (= (road-length city-loc-216 city-loc-96) 19)
  ; 3273,1193 -> 3092,1192
  (road city-loc-96 city-loc-216)
  (= (road-length city-loc-96 city-loc-216) 19)
  ; 1961,547 -> 1896,377
  (road city-loc-217 city-loc-88)
  (= (road-length city-loc-217 city-loc-88) 19)
  ; 1896,377 -> 1961,547
  (road city-loc-88 city-loc-217)
  (= (road-length city-loc-88 city-loc-217) 19)
  ; 1961,547 -> 2015,411
  (road city-loc-217 city-loc-155)
  (= (road-length city-loc-217 city-loc-155) 15)
  ; 2015,411 -> 1961,547
  (road city-loc-155 city-loc-217)
  (= (road-length city-loc-155 city-loc-217) 15)
  ; 1961,547 -> 2052,646
  (road city-loc-217 city-loc-205)
  (= (road-length city-loc-217 city-loc-205) 14)
  ; 2052,646 -> 1961,547
  (road city-loc-205 city-loc-217)
  (= (road-length city-loc-205 city-loc-217) 14)
  ; 2472,833 -> 2592,779
  (road city-loc-218 city-loc-78)
  (= (road-length city-loc-218 city-loc-78) 14)
  ; 2592,779 -> 2472,833
  (road city-loc-78 city-loc-218)
  (= (road-length city-loc-78 city-loc-218) 14)
  ; 2472,833 -> 2362,823
  (road city-loc-218 city-loc-177)
  (= (road-length city-loc-218 city-loc-177) 11)
  ; 2362,823 -> 2472,833
  (road city-loc-177 city-loc-218)
  (= (road-length city-loc-177 city-loc-218) 11)
  ; 2472,833 -> 2634,901
  (road city-loc-218 city-loc-215)
  (= (road-length city-loc-218 city-loc-215) 18)
  ; 2634,901 -> 2472,833
  (road city-loc-215 city-loc-218)
  (= (road-length city-loc-215 city-loc-218) 18)
  ; 892,2968 -> 783,3033
  (road city-loc-219 city-loc-13)
  (= (road-length city-loc-219 city-loc-13) 13)
  ; 783,3033 -> 892,2968
  (road city-loc-13 city-loc-219)
  (= (road-length city-loc-13 city-loc-219) 13)
  ; 892,2968 -> 974,3053
  (road city-loc-219 city-loc-95)
  (= (road-length city-loc-219 city-loc-95) 12)
  ; 974,3053 -> 892,2968
  (road city-loc-95 city-loc-219)
  (= (road-length city-loc-95 city-loc-219) 12)
  ; 892,2968 -> 793,2874
  (road city-loc-219 city-loc-124)
  (= (road-length city-loc-219 city-loc-124) 14)
  ; 793,2874 -> 892,2968
  (road city-loc-124 city-loc-219)
  (= (road-length city-loc-124 city-loc-219) 14)
  ; 3112,301 -> 3139,145
  (road city-loc-220 city-loc-15)
  (= (road-length city-loc-220 city-loc-15) 16)
  ; 3139,145 -> 3112,301
  (road city-loc-15 city-loc-220)
  (= (road-length city-loc-15 city-loc-220) 16)
  ; 3112,301 -> 2980,238
  (road city-loc-220 city-loc-85)
  (= (road-length city-loc-220 city-loc-85) 15)
  ; 2980,238 -> 3112,301
  (road city-loc-85 city-loc-220)
  (= (road-length city-loc-85 city-loc-220) 15)
  ; 3112,301 -> 3110,438
  (road city-loc-220 city-loc-179)
  (= (road-length city-loc-220 city-loc-179) 14)
  ; 3110,438 -> 3112,301
  (road city-loc-179 city-loc-220)
  (= (road-length city-loc-179 city-loc-220) 14)
  ; 708,1790 -> 710,1605
  (road city-loc-221 city-loc-3)
  (= (road-length city-loc-221 city-loc-3) 19)
  ; 710,1605 -> 708,1790
  (road city-loc-3 city-loc-221)
  (= (road-length city-loc-3 city-loc-221) 19)
  ; 708,1790 -> 866,1867
  (road city-loc-221 city-loc-21)
  (= (road-length city-loc-221 city-loc-21) 18)
  ; 866,1867 -> 708,1790
  (road city-loc-21 city-loc-221)
  (= (road-length city-loc-21 city-loc-221) 18)
  ; 3015,3323 -> 2908,3240
  (road city-loc-222 city-loc-27)
  (= (road-length city-loc-222 city-loc-27) 14)
  ; 2908,3240 -> 3015,3323
  (road city-loc-27 city-loc-222)
  (= (road-length city-loc-27 city-loc-222) 14)
  ; 2069,2094 -> 2204,2221
  (road city-loc-223 city-loc-137)
  (= (road-length city-loc-223 city-loc-137) 19)
  ; 2204,2221 -> 2069,2094
  (road city-loc-137 city-loc-223)
  (= (road-length city-loc-137 city-loc-223) 19)
  ; 2069,2094 -> 2185,2025
  (road city-loc-223 city-loc-163)
  (= (road-length city-loc-223 city-loc-163) 14)
  ; 2185,2025 -> 2069,2094
  (road city-loc-163 city-loc-223)
  (= (road-length city-loc-163 city-loc-223) 14)
  ; 1836,14 -> 1846,127
  (road city-loc-225 city-loc-192)
  (= (road-length city-loc-225 city-loc-192) 12)
  ; 1846,127 -> 1836,14
  (road city-loc-192 city-loc-225)
  (= (road-length city-loc-192 city-loc-225) 12)
  ; 1836,14 -> 1960,40
  (road city-loc-225 city-loc-198)
  (= (road-length city-loc-225 city-loc-198) 13)
  ; 1960,40 -> 1836,14
  (road city-loc-198 city-loc-225)
  (= (road-length city-loc-198 city-loc-225) 13)
  ; 2908,166 -> 2786,183
  (road city-loc-226 city-loc-64)
  (= (road-length city-loc-226 city-loc-64) 13)
  ; 2786,183 -> 2908,166
  (road city-loc-64 city-loc-226)
  (= (road-length city-loc-64 city-loc-226) 13)
  ; 2908,166 -> 2980,238
  (road city-loc-226 city-loc-85)
  (= (road-length city-loc-226 city-loc-85) 11)
  ; 2980,238 -> 2908,166
  (road city-loc-85 city-loc-226)
  (= (road-length city-loc-85 city-loc-226) 11)
  ; 3228,1541 -> 3082,1518
  (road city-loc-227 city-loc-160)
  (= (road-length city-loc-227 city-loc-160) 15)
  ; 3082,1518 -> 3228,1541
  (road city-loc-160 city-loc-227)
  (= (road-length city-loc-160 city-loc-227) 15)
  ; 3228,1541 -> 3226,1725
  (road city-loc-227 city-loc-194)
  (= (road-length city-loc-227 city-loc-194) 19)
  ; 3226,1725 -> 3228,1541
  (road city-loc-194 city-loc-227)
  (= (road-length city-loc-194 city-loc-227) 19)
  ; 2718,1036 -> 2634,901
  (road city-loc-229 city-loc-215)
  (= (road-length city-loc-229 city-loc-215) 16)
  ; 2634,901 -> 2718,1036
  (road city-loc-215 city-loc-229)
  (= (road-length city-loc-215 city-loc-229) 16)
  ; 2247,2884 -> 2374,2831
  (road city-loc-230 city-loc-123)
  (= (road-length city-loc-230 city-loc-123) 14)
  ; 2374,2831 -> 2247,2884
  (road city-loc-123 city-loc-230)
  (= (road-length city-loc-123 city-loc-230) 14)
  ; 2247,2884 -> 2276,2780
  (road city-loc-230 city-loc-167)
  (= (road-length city-loc-230 city-loc-167) 11)
  ; 2276,2780 -> 2247,2884
  (road city-loc-167 city-loc-230)
  (= (road-length city-loc-167 city-loc-230) 11)
  ; 2247,2884 -> 2144,2857
  (road city-loc-230 city-loc-187)
  (= (road-length city-loc-230 city-loc-187) 11)
  ; 2144,2857 -> 2247,2884
  (road city-loc-187 city-loc-230)
  (= (road-length city-loc-187 city-loc-230) 11)
  ; 3320,1368 -> 3273,1193
  (road city-loc-231 city-loc-96)
  (= (road-length city-loc-231 city-loc-96) 19)
  ; 3273,1193 -> 3320,1368
  (road city-loc-96 city-loc-231)
  (= (road-length city-loc-96 city-loc-231) 19)
  ; 1032,146 -> 1150,180
  (road city-loc-233 city-loc-120)
  (= (road-length city-loc-233 city-loc-120) 13)
  ; 1150,180 -> 1032,146
  (road city-loc-120 city-loc-233)
  (= (road-length city-loc-120 city-loc-233) 13)
  ; 921,1240 -> 1005,1163
  (road city-loc-234 city-loc-38)
  (= (road-length city-loc-234 city-loc-38) 12)
  ; 1005,1163 -> 921,1240
  (road city-loc-38 city-loc-234)
  (= (road-length city-loc-38 city-loc-234) 12)
  ; 921,1240 -> 920,1424
  (road city-loc-234 city-loc-134)
  (= (road-length city-loc-234 city-loc-134) 19)
  ; 920,1424 -> 921,1240
  (road city-loc-134 city-loc-234)
  (= (road-length city-loc-134 city-loc-234) 19)
  ; 921,1240 -> 1063,1332
  (road city-loc-234 city-loc-146)
  (= (road-length city-loc-234 city-loc-146) 17)
  ; 1063,1332 -> 921,1240
  (road city-loc-146 city-loc-234)
  (= (road-length city-loc-146 city-loc-234) 17)
  ; 2772,522 -> 2766,699
  (road city-loc-235 city-loc-34)
  (= (road-length city-loc-235 city-loc-34) 18)
  ; 2766,699 -> 2772,522
  (road city-loc-34 city-loc-235)
  (= (road-length city-loc-34 city-loc-235) 18)
  ; 2772,522 -> 2910,543
  (road city-loc-235 city-loc-103)
  (= (road-length city-loc-235 city-loc-103) 14)
  ; 2910,543 -> 2772,522
  (road city-loc-103 city-loc-235)
  (= (road-length city-loc-103 city-loc-235) 14)
  ; 1068,613 -> 892,638
  (road city-loc-236 city-loc-53)
  (= (road-length city-loc-236 city-loc-53) 18)
  ; 892,638 -> 1068,613
  (road city-loc-53 city-loc-236)
  (= (road-length city-loc-53 city-loc-236) 18)
  ; 1068,613 -> 1198,631
  (road city-loc-236 city-loc-80)
  (= (road-length city-loc-236 city-loc-80) 14)
  ; 1198,631 -> 1068,613
  (road city-loc-80 city-loc-236)
  (= (road-length city-loc-80 city-loc-236) 14)
  ; 1068,613 -> 1140,488
  (road city-loc-236 city-loc-165)
  (= (road-length city-loc-236 city-loc-165) 15)
  ; 1140,488 -> 1068,613
  (road city-loc-165 city-loc-236)
  (= (road-length city-loc-165 city-loc-236) 15)
  ; 2772,2268 -> 2730,2146
  (road city-loc-237 city-loc-90)
  (= (road-length city-loc-237 city-loc-90) 13)
  ; 2730,2146 -> 2772,2268
  (road city-loc-90 city-loc-237)
  (= (road-length city-loc-90 city-loc-237) 13)
  ; 2772,2268 -> 2794,2456
  (road city-loc-237 city-loc-118)
  (= (road-length city-loc-237 city-loc-118) 19)
  ; 2794,2456 -> 2772,2268
  (road city-loc-118 city-loc-237)
  (= (road-length city-loc-118 city-loc-237) 19)
  ; 2884,980 -> 3025,869
  (road city-loc-238 city-loc-142)
  (= (road-length city-loc-238 city-loc-142) 18)
  ; 3025,869 -> 2884,980
  (road city-loc-142 city-loc-238)
  (= (road-length city-loc-142 city-loc-238) 18)
  ; 2884,980 -> 2718,1036
  (road city-loc-238 city-loc-229)
  (= (road-length city-loc-238 city-loc-229) 18)
  ; 2718,1036 -> 2884,980
  (road city-loc-229 city-loc-238)
  (= (road-length city-loc-229 city-loc-238) 18)
  ; 1157,722 -> 1137,907
  (road city-loc-239 city-loc-76)
  (= (road-length city-loc-239 city-loc-76) 19)
  ; 1137,907 -> 1157,722
  (road city-loc-76 city-loc-239)
  (= (road-length city-loc-76 city-loc-239) 19)
  ; 1157,722 -> 1198,631
  (road city-loc-239 city-loc-80)
  (= (road-length city-loc-239 city-loc-80) 10)
  ; 1198,631 -> 1157,722
  (road city-loc-80 city-loc-239)
  (= (road-length city-loc-80 city-loc-239) 10)
  ; 1157,722 -> 1283,787
  (road city-loc-239 city-loc-147)
  (= (road-length city-loc-239 city-loc-147) 15)
  ; 1283,787 -> 1157,722
  (road city-loc-147 city-loc-239)
  (= (road-length city-loc-147 city-loc-239) 15)
  ; 1157,722 -> 1068,613
  (road city-loc-239 city-loc-236)
  (= (road-length city-loc-239 city-loc-236) 15)
  ; 1068,613 -> 1157,722
  (road city-loc-236 city-loc-239)
  (= (road-length city-loc-236 city-loc-239) 15)
  ; 879,3201 -> 783,3033
  (road city-loc-240 city-loc-13)
  (= (road-length city-loc-240 city-loc-13) 20)
  ; 783,3033 -> 879,3201
  (road city-loc-13 city-loc-240)
  (= (road-length city-loc-13 city-loc-240) 20)
  ; 879,3201 -> 763,3166
  (road city-loc-240 city-loc-74)
  (= (road-length city-loc-240 city-loc-74) 13)
  ; 763,3166 -> 879,3201
  (road city-loc-74 city-loc-240)
  (= (road-length city-loc-74 city-loc-240) 13)
  ; 879,3201 -> 919,3352
  (road city-loc-240 city-loc-93)
  (= (road-length city-loc-240 city-loc-93) 16)
  ; 919,3352 -> 879,3201
  (road city-loc-93 city-loc-240)
  (= (road-length city-loc-93 city-loc-240) 16)
  ; 879,3201 -> 974,3053
  (road city-loc-240 city-loc-95)
  (= (road-length city-loc-240 city-loc-95) 18)
  ; 974,3053 -> 879,3201
  (road city-loc-95 city-loc-240)
  (= (road-length city-loc-95 city-loc-240) 18)
  ; 2094,2959 -> 2144,2857
  (road city-loc-241 city-loc-187)
  (= (road-length city-loc-241 city-loc-187) 12)
  ; 2144,2857 -> 2094,2959
  (road city-loc-187 city-loc-241)
  (= (road-length city-loc-187 city-loc-241) 12)
  ; 2094,2959 -> 2247,2884
  (road city-loc-241 city-loc-230)
  (= (road-length city-loc-241 city-loc-230) 17)
  ; 2247,2884 -> 2094,2959
  (road city-loc-230 city-loc-241)
  (= (road-length city-loc-230 city-loc-241) 17)
  ; 1161,2618 -> 1250,2760
  (road city-loc-242 city-loc-46)
  (= (road-length city-loc-242 city-loc-46) 17)
  ; 1250,2760 -> 1161,2618
  (road city-loc-46 city-loc-242)
  (= (road-length city-loc-46 city-loc-242) 17)
  ; 1161,2618 -> 1077,2488
  (road city-loc-242 city-loc-84)
  (= (road-length city-loc-242 city-loc-84) 16)
  ; 1077,2488 -> 1161,2618
  (road city-loc-84 city-loc-242)
  (= (road-length city-loc-84 city-loc-242) 16)
  ; 1161,2618 -> 1115,2790
  (road city-loc-242 city-loc-157)
  (= (road-length city-loc-242 city-loc-157) 18)
  ; 1115,2790 -> 1161,2618
  (road city-loc-157 city-loc-242)
  (= (road-length city-loc-157 city-loc-242) 18)
  ; 1161,2618 -> 1281,2602
  (road city-loc-242 city-loc-158)
  (= (road-length city-loc-242 city-loc-158) 13)
  ; 1281,2602 -> 1161,2618
  (road city-loc-158 city-loc-242)
  (= (road-length city-loc-158 city-loc-242) 13)
  ; 1642,1157 -> 1570,1254
  (road city-loc-243 city-loc-54)
  (= (road-length city-loc-243 city-loc-54) 13)
  ; 1570,1254 -> 1642,1157
  (road city-loc-54 city-loc-243)
  (= (road-length city-loc-54 city-loc-243) 13)
  ; 1642,1157 -> 1820,1172
  (road city-loc-243 city-loc-151)
  (= (road-length city-loc-243 city-loc-151) 18)
  ; 1820,1172 -> 1642,1157
  (road city-loc-151 city-loc-243)
  (= (road-length city-loc-151 city-loc-243) 18)
  ; 2188,2677 -> 2276,2780
  (road city-loc-244 city-loc-167)
  (= (road-length city-loc-244 city-loc-167) 14)
  ; 2276,2780 -> 2188,2677
  (road city-loc-167 city-loc-244)
  (= (road-length city-loc-167 city-loc-244) 14)
  ; 2188,2677 -> 2144,2857
  (road city-loc-244 city-loc-187)
  (= (road-length city-loc-244 city-loc-187) 19)
  ; 2144,2857 -> 2188,2677
  (road city-loc-187 city-loc-244)
  (= (road-length city-loc-187 city-loc-244) 19)
  ; 1696,2753 -> 1625,2669
  (road city-loc-245 city-loc-52)
  (= (road-length city-loc-245 city-loc-52) 11)
  ; 1625,2669 -> 1696,2753
  (road city-loc-52 city-loc-245)
  (= (road-length city-loc-52 city-loc-245) 11)
  ; 1696,2753 -> 1762,2915
  (road city-loc-245 city-loc-69)
  (= (road-length city-loc-245 city-loc-69) 18)
  ; 1762,2915 -> 1696,2753
  (road city-loc-69 city-loc-245)
  (= (road-length city-loc-69 city-loc-245) 18)
  ; 2958,2244 -> 2978,2392
  (road city-loc-246 city-loc-70)
  (= (road-length city-loc-246 city-loc-70) 15)
  ; 2978,2392 -> 2958,2244
  (road city-loc-70 city-loc-246)
  (= (road-length city-loc-70 city-loc-246) 15)
  ; 2958,2244 -> 2934,2071
  (road city-loc-246 city-loc-175)
  (= (road-length city-loc-246 city-loc-175) 18)
  ; 2934,2071 -> 2958,2244
  (road city-loc-175 city-loc-246)
  (= (road-length city-loc-175 city-loc-246) 18)
  ; 2958,2244 -> 3105,2120
  (road city-loc-246 city-loc-180)
  (= (road-length city-loc-246 city-loc-180) 20)
  ; 3105,2120 -> 2958,2244
  (road city-loc-180 city-loc-246)
  (= (road-length city-loc-180 city-loc-246) 20)
  ; 2958,2244 -> 2772,2268
  (road city-loc-246 city-loc-237)
  (= (road-length city-loc-246 city-loc-237) 19)
  ; 2772,2268 -> 2958,2244
  (road city-loc-237 city-loc-246)
  (= (road-length city-loc-237 city-loc-246) 19)
  ; 1286,1283 -> 1378,1401
  (road city-loc-247 city-loc-18)
  (= (road-length city-loc-247 city-loc-18) 15)
  ; 1378,1401 -> 1286,1283
  (road city-loc-18 city-loc-247)
  (= (road-length city-loc-18 city-loc-247) 15)
  ; 1286,1283 -> 1217,1415
  (road city-loc-247 city-loc-86)
  (= (road-length city-loc-247 city-loc-86) 15)
  ; 1217,1415 -> 1286,1283
  (road city-loc-86 city-loc-247)
  (= (road-length city-loc-86 city-loc-247) 15)
  ; 1286,1283 -> 1171,1290
  (road city-loc-247 city-loc-200)
  (= (road-length city-loc-247 city-loc-200) 12)
  ; 1171,1290 -> 1286,1283
  (road city-loc-200 city-loc-247)
  (= (road-length city-loc-200 city-loc-247) 12)
  ; 960,2062 -> 1007,2169
  (road city-loc-248 city-loc-28)
  (= (road-length city-loc-248 city-loc-28) 12)
  ; 1007,2169 -> 960,2062
  (road city-loc-28 city-loc-248)
  (= (road-length city-loc-28 city-loc-248) 12)
  ; 1481,847 -> 1466,1022
  (road city-loc-249 city-loc-110)
  (= (road-length city-loc-249 city-loc-110) 18)
  ; 1466,1022 -> 1481,847
  (road city-loc-110 city-loc-249)
  (= (road-length city-loc-110 city-loc-249) 18)
  ; 1481,847 -> 1636,910
  (road city-loc-249 city-loc-210)
  (= (road-length city-loc-249 city-loc-210) 17)
  ; 1636,910 -> 1481,847
  (road city-loc-210 city-loc-249)
  (= (road-length city-loc-210 city-loc-249) 17)
  ; 1498,1465 -> 1378,1401
  (road city-loc-250 city-loc-18)
  (= (road-length city-loc-250 city-loc-18) 14)
  ; 1378,1401 -> 1498,1465
  (road city-loc-18 city-loc-250)
  (= (road-length city-loc-18 city-loc-250) 14)
  ; 361,660 -> 305,797
  (road city-loc-251 city-loc-138)
  (= (road-length city-loc-251 city-loc-138) 15)
  ; 305,797 -> 361,660
  (road city-loc-138 city-loc-251)
  (= (road-length city-loc-138 city-loc-251) 15)
  ; 361,660 -> 252,629
  (road city-loc-251 city-loc-143)
  (= (road-length city-loc-251 city-loc-143) 12)
  ; 252,629 -> 361,660
  (road city-loc-143 city-loc-251)
  (= (road-length city-loc-143 city-loc-251) 12)
  ; 361,660 -> 418,778
  (road city-loc-251 city-loc-144)
  (= (road-length city-loc-251 city-loc-144) 14)
  ; 418,778 -> 361,660
  (road city-loc-144 city-loc-251)
  (= (road-length city-loc-144 city-loc-251) 14)
  ; 3318,2924 -> 3193,2857
  (road city-loc-252 city-loc-36)
  (= (road-length city-loc-252 city-loc-36) 15)
  ; 3193,2857 -> 3318,2924
  (road city-loc-36 city-loc-252)
  (= (road-length city-loc-36 city-loc-252) 15)
  ; 3318,2924 -> 3232,3007
  (road city-loc-252 city-loc-182)
  (= (road-length city-loc-252 city-loc-182) 12)
  ; 3232,3007 -> 3318,2924
  (road city-loc-182 city-loc-252)
  (= (road-length city-loc-182 city-loc-252) 12)
  ; 1171,1754 -> 1139,1627
  (road city-loc-253 city-loc-196)
  (= (road-length city-loc-253 city-loc-196) 14)
  ; 1139,1627 -> 1171,1754
  (road city-loc-196 city-loc-253)
  (= (road-length city-loc-196 city-loc-253) 14)
  ; 1171,1754 -> 1288,1887
  (road city-loc-253 city-loc-197)
  (= (road-length city-loc-253 city-loc-197) 18)
  ; 1288,1887 -> 1171,1754
  (road city-loc-197 city-loc-253)
  (= (road-length city-loc-197 city-loc-253) 18)
  ; 1081,3203 -> 974,3053
  (road city-loc-254 city-loc-95)
  (= (road-length city-loc-254 city-loc-95) 19)
  ; 974,3053 -> 1081,3203
  (road city-loc-95 city-loc-254)
  (= (road-length city-loc-95 city-loc-254) 19)
  ; 1081,3203 -> 1188,3117
  (road city-loc-254 city-loc-126)
  (= (road-length city-loc-254 city-loc-126) 14)
  ; 1188,3117 -> 1081,3203
  (road city-loc-126 city-loc-254)
  (= (road-length city-loc-126 city-loc-254) 14)
  ; 2093,1014 -> 1941,1107
  (road city-loc-255 city-loc-2)
  (= (road-length city-loc-255 city-loc-2) 18)
  ; 1941,1107 -> 2093,1014
  (road city-loc-2 city-loc-255)
  (= (road-length city-loc-2 city-loc-255) 18)
  ; 2093,1014 -> 2254,1109
  (road city-loc-255 city-loc-11)
  (= (road-length city-loc-255 city-loc-11) 19)
  ; 2254,1109 -> 2093,1014
  (road city-loc-11 city-loc-255)
  (= (road-length city-loc-11 city-loc-255) 19)
  ; 2093,1014 -> 2228,992
  (road city-loc-255 city-loc-63)
  (= (road-length city-loc-255 city-loc-63) 14)
  ; 2228,992 -> 2093,1014
  (road city-loc-63 city-loc-255)
  (= (road-length city-loc-63 city-loc-255) 14)
  ; 2093,1014 -> 1975,883
  (road city-loc-255 city-loc-184)
  (= (road-length city-loc-255 city-loc-184) 18)
  ; 1975,883 -> 2093,1014
  (road city-loc-184 city-loc-255)
  (= (road-length city-loc-184 city-loc-255) 18)
  ; 101,980 -> 229,866
  (road city-loc-256 city-loc-66)
  (= (road-length city-loc-256 city-loc-66) 18)
  ; 229,866 -> 101,980
  (road city-loc-66 city-loc-256)
  (= (road-length city-loc-66 city-loc-256) 18)
  ; 1010,2654 -> 937,2729
  (road city-loc-257 city-loc-59)
  (= (road-length city-loc-257 city-loc-59) 11)
  ; 937,2729 -> 1010,2654
  (road city-loc-59 city-loc-257)
  (= (road-length city-loc-59 city-loc-257) 11)
  ; 1010,2654 -> 1077,2488
  (road city-loc-257 city-loc-84)
  (= (road-length city-loc-257 city-loc-84) 18)
  ; 1077,2488 -> 1010,2654
  (road city-loc-84 city-loc-257)
  (= (road-length city-loc-84 city-loc-257) 18)
  ; 1010,2654 -> 1115,2790
  (road city-loc-257 city-loc-157)
  (= (road-length city-loc-257 city-loc-157) 18)
  ; 1115,2790 -> 1010,2654
  (road city-loc-157 city-loc-257)
  (= (road-length city-loc-157 city-loc-257) 18)
  ; 1010,2654 -> 1161,2618
  (road city-loc-257 city-loc-242)
  (= (road-length city-loc-257 city-loc-242) 16)
  ; 1161,2618 -> 1010,2654
  (road city-loc-242 city-loc-257)
  (= (road-length city-loc-242 city-loc-257) 16)
  ; 2107,3316 -> 1952,3287
  (road city-loc-258 city-loc-22)
  (= (road-length city-loc-258 city-loc-22) 16)
  ; 1952,3287 -> 2107,3316
  (road city-loc-22 city-loc-258)
  (= (road-length city-loc-22 city-loc-258) 16)
  ; 203,2278 -> 53,2154
  (road city-loc-259 city-loc-89)
  (= (road-length city-loc-259 city-loc-89) 20)
  ; 53,2154 -> 203,2278
  (road city-loc-89 city-loc-259)
  (= (road-length city-loc-89 city-loc-259) 20)
  ; 203,2278 -> 260,2362
  (road city-loc-259 city-loc-214)
  (= (road-length city-loc-259 city-loc-214) 11)
  ; 260,2362 -> 203,2278
  (road city-loc-214 city-loc-259)
  (= (road-length city-loc-214 city-loc-259) 11)
  ; 1371,874 -> 1271,978
  (road city-loc-260 city-loc-65)
  (= (road-length city-loc-260 city-loc-65) 15)
  ; 1271,978 -> 1371,874
  (road city-loc-65 city-loc-260)
  (= (road-length city-loc-65 city-loc-260) 15)
  ; 1371,874 -> 1466,1022
  (road city-loc-260 city-loc-110)
  (= (road-length city-loc-260 city-loc-110) 18)
  ; 1466,1022 -> 1371,874
  (road city-loc-110 city-loc-260)
  (= (road-length city-loc-110 city-loc-260) 18)
  ; 1371,874 -> 1283,787
  (road city-loc-260 city-loc-147)
  (= (road-length city-loc-260 city-loc-147) 13)
  ; 1283,787 -> 1371,874
  (road city-loc-147 city-loc-260)
  (= (road-length city-loc-147 city-loc-260) 13)
  ; 1371,874 -> 1481,847
  (road city-loc-260 city-loc-249)
  (= (road-length city-loc-260 city-loc-249) 12)
  ; 1481,847 -> 1371,874
  (road city-loc-249 city-loc-260)
  (= (road-length city-loc-249 city-loc-260) 12)
  ; 88,829 -> 229,866
  (road city-loc-261 city-loc-66)
  (= (road-length city-loc-261 city-loc-66) 15)
  ; 229,866 -> 88,829
  (road city-loc-66 city-loc-261)
  (= (road-length city-loc-66 city-loc-261) 15)
  ; 88,829 -> 101,980
  (road city-loc-261 city-loc-256)
  (= (road-length city-loc-261 city-loc-256) 16)
  ; 101,980 -> 88,829
  (road city-loc-256 city-loc-261)
  (= (road-length city-loc-256 city-loc-261) 16)
  ; 1594,773 -> 1601,625
  (road city-loc-262 city-loc-49)
  (= (road-length city-loc-262 city-loc-49) 15)
  ; 1601,625 -> 1594,773
  (road city-loc-49 city-loc-262)
  (= (road-length city-loc-49 city-loc-262) 15)
  ; 1594,773 -> 1636,910
  (road city-loc-262 city-loc-210)
  (= (road-length city-loc-262 city-loc-210) 15)
  ; 1636,910 -> 1594,773
  (road city-loc-210 city-loc-262)
  (= (road-length city-loc-210 city-loc-262) 15)
  ; 1594,773 -> 1481,847
  (road city-loc-262 city-loc-249)
  (= (road-length city-loc-262 city-loc-249) 14)
  ; 1481,847 -> 1594,773
  (road city-loc-249 city-loc-262)
  (= (road-length city-loc-249 city-loc-262) 14)
  ; 2756,1173 -> 2877,1204
  (road city-loc-263 city-loc-97)
  (= (road-length city-loc-263 city-loc-97) 13)
  ; 2877,1204 -> 2756,1173
  (road city-loc-97 city-loc-263)
  (= (road-length city-loc-97 city-loc-263) 13)
  ; 2756,1173 -> 2718,1036
  (road city-loc-263 city-loc-229)
  (= (road-length city-loc-263 city-loc-229) 15)
  ; 2718,1036 -> 2756,1173
  (road city-loc-229 city-loc-263)
  (= (road-length city-loc-229 city-loc-263) 15)
  ; 2082,2243 -> 2204,2221
  (road city-loc-264 city-loc-137)
  (= (road-length city-loc-264 city-loc-137) 13)
  ; 2204,2221 -> 2082,2243
  (road city-loc-137 city-loc-264)
  (= (road-length city-loc-137 city-loc-264) 13)
  ; 2082,2243 -> 2069,2094
  (road city-loc-264 city-loc-223)
  (= (road-length city-loc-264 city-loc-223) 15)
  ; 2069,2094 -> 2082,2243
  (road city-loc-223 city-loc-264)
  (= (road-length city-loc-223 city-loc-264) 15)
  ; 79,592 -> 252,629
  (road city-loc-265 city-loc-143)
  (= (road-length city-loc-265 city-loc-143) 18)
  ; 252,629 -> 79,592
  (road city-loc-143 city-loc-265)
  (= (road-length city-loc-143 city-loc-265) 18)
  ; 2426,450 -> 2297,341
  (road city-loc-266 city-loc-41)
  (= (road-length city-loc-266 city-loc-41) 17)
  ; 2297,341 -> 2426,450
  (road city-loc-41 city-loc-266)
  (= (road-length city-loc-41 city-loc-266) 17)
  ; 2426,450 -> 2464,344
  (road city-loc-266 city-loc-67)
  (= (road-length city-loc-266 city-loc-67) 12)
  ; 2464,344 -> 2426,450
  (road city-loc-67 city-loc-266)
  (= (road-length city-loc-67 city-loc-266) 12)
  ; 2426,450 -> 2311,481
  (road city-loc-266 city-loc-127)
  (= (road-length city-loc-266 city-loc-127) 12)
  ; 2311,481 -> 2426,450
  (road city-loc-127 city-loc-266)
  (= (road-length city-loc-127 city-loc-266) 12)
  ; 2732,76 -> 2786,183
  (road city-loc-267 city-loc-64)
  (= (road-length city-loc-267 city-loc-64) 12)
  ; 2786,183 -> 2732,76
  (road city-loc-64 city-loc-267)
  (= (road-length city-loc-64 city-loc-267) 12)
  ; 172,1948 -> 276,1857
  (road city-loc-268 city-loc-122)
  (= (road-length city-loc-268 city-loc-122) 14)
  ; 276,1857 -> 172,1948
  (road city-loc-122 city-loc-268)
  (= (road-length city-loc-122 city-loc-268) 14)
  ; 447,2238 -> 547,2127
  (road city-loc-269 city-loc-208)
  (= (road-length city-loc-269 city-loc-208) 15)
  ; 547,2127 -> 447,2238
  (road city-loc-208 city-loc-269)
  (= (road-length city-loc-208 city-loc-269) 15)
  ; 2857,815 -> 2766,699
  (road city-loc-270 city-loc-34)
  (= (road-length city-loc-270 city-loc-34) 15)
  ; 2766,699 -> 2857,815
  (road city-loc-34 city-loc-270)
  (= (road-length city-loc-34 city-loc-270) 15)
  ; 2857,815 -> 2719,801
  (road city-loc-270 city-loc-104)
  (= (road-length city-loc-270 city-loc-104) 14)
  ; 2719,801 -> 2857,815
  (road city-loc-104 city-loc-270)
  (= (road-length city-loc-104 city-loc-270) 14)
  ; 2857,815 -> 3025,869
  (road city-loc-270 city-loc-142)
  (= (road-length city-loc-270 city-loc-142) 18)
  ; 3025,869 -> 2857,815
  (road city-loc-142 city-loc-270)
  (= (road-length city-loc-142 city-loc-270) 18)
  ; 2857,815 -> 2884,980
  (road city-loc-270 city-loc-238)
  (= (road-length city-loc-270 city-loc-238) 17)
  ; 2884,980 -> 2857,815
  (road city-loc-238 city-loc-270)
  (= (road-length city-loc-238 city-loc-270) 17)
  ; 1513,2289 -> 1661,2214
  (road city-loc-271 city-loc-98)
  (= (road-length city-loc-271 city-loc-98) 17)
  ; 1661,2214 -> 1513,2289
  (road city-loc-98 city-loc-271)
  (= (road-length city-loc-98 city-loc-271) 17)
  ; 1513,2289 -> 1429,2147
  (road city-loc-271 city-loc-203)
  (= (road-length city-loc-271 city-loc-203) 17)
  ; 1429,2147 -> 1513,2289
  (road city-loc-203 city-loc-271)
  (= (road-length city-loc-203 city-loc-271) 17)
  ; 2379,1440 -> 2218,1375
  (road city-loc-273 city-loc-60)
  (= (road-length city-loc-273 city-loc-60) 18)
  ; 2218,1375 -> 2379,1440
  (road city-loc-60 city-loc-273)
  (= (road-length city-loc-60 city-loc-273) 18)
  ; 2379,1440 -> 2313,1532
  (road city-loc-273 city-loc-130)
  (= (road-length city-loc-273 city-loc-130) 12)
  ; 2313,1532 -> 2379,1440
  (road city-loc-130 city-loc-273)
  (= (road-length city-loc-130 city-loc-273) 12)
  ; 2379,1440 -> 2457,1577
  (road city-loc-273 city-loc-201)
  (= (road-length city-loc-273 city-loc-201) 16)
  ; 2457,1577 -> 2379,1440
  (road city-loc-201 city-loc-273)
  (= (road-length city-loc-201 city-loc-273) 16)
  ; 1270,1641 -> 1256,1520
  (road city-loc-274 city-loc-48)
  (= (road-length city-loc-274 city-loc-48) 13)
  ; 1256,1520 -> 1270,1641
  (road city-loc-48 city-loc-274)
  (= (road-length city-loc-48 city-loc-274) 13)
  ; 1270,1641 -> 1139,1627
  (road city-loc-274 city-loc-196)
  (= (road-length city-loc-274 city-loc-196) 14)
  ; 1139,1627 -> 1270,1641
  (road city-loc-196 city-loc-274)
  (= (road-length city-loc-196 city-loc-274) 14)
  ; 1270,1641 -> 1171,1754
  (road city-loc-274 city-loc-253)
  (= (road-length city-loc-274 city-loc-253) 15)
  ; 1171,1754 -> 1270,1641
  (road city-loc-253 city-loc-274)
  (= (road-length city-loc-253 city-loc-274) 15)
  ; 664,2827 -> 733,2703
  (road city-loc-276 city-loc-5)
  (= (road-length city-loc-276 city-loc-5) 15)
  ; 733,2703 -> 664,2827
  (road city-loc-5 city-loc-276)
  (= (road-length city-loc-5 city-loc-276) 15)
  ; 664,2827 -> 793,2874
  (road city-loc-276 city-loc-124)
  (= (road-length city-loc-276 city-loc-124) 14)
  ; 793,2874 -> 664,2827
  (road city-loc-124 city-loc-276)
  (= (road-length city-loc-124 city-loc-276) 14)
  ; 664,2827 -> 504,2742
  (road city-loc-276 city-loc-232)
  (= (road-length city-loc-276 city-loc-232) 19)
  ; 504,2742 -> 664,2827
  (road city-loc-232 city-loc-276)
  (= (road-length city-loc-232 city-loc-276) 19)
  ; 145,735 -> 229,866
  (road city-loc-277 city-loc-66)
  (= (road-length city-loc-277 city-loc-66) 16)
  ; 229,866 -> 145,735
  (road city-loc-66 city-loc-277)
  (= (road-length city-loc-66 city-loc-277) 16)
  ; 145,735 -> 305,797
  (road city-loc-277 city-loc-138)
  (= (road-length city-loc-277 city-loc-138) 18)
  ; 305,797 -> 145,735
  (road city-loc-138 city-loc-277)
  (= (road-length city-loc-138 city-loc-277) 18)
  ; 145,735 -> 252,629
  (road city-loc-277 city-loc-143)
  (= (road-length city-loc-277 city-loc-143) 16)
  ; 252,629 -> 145,735
  (road city-loc-143 city-loc-277)
  (= (road-length city-loc-143 city-loc-277) 16)
  ; 145,735 -> 88,829
  (road city-loc-277 city-loc-261)
  (= (road-length city-loc-277 city-loc-261) 11)
  ; 88,829 -> 145,735
  (road city-loc-261 city-loc-277)
  (= (road-length city-loc-261 city-loc-277) 11)
  ; 145,735 -> 79,592
  (road city-loc-277 city-loc-265)
  (= (road-length city-loc-277 city-loc-265) 16)
  ; 79,592 -> 145,735
  (road city-loc-265 city-loc-277)
  (= (road-length city-loc-265 city-loc-277) 16)
  ; 1239,2949 -> 1250,2760
  (road city-loc-278 city-loc-46)
  (= (road-length city-loc-278 city-loc-46) 19)
  ; 1250,2760 -> 1239,2949
  (road city-loc-46 city-loc-278)
  (= (road-length city-loc-46 city-loc-278) 19)
  ; 1239,2949 -> 1188,3117
  (road city-loc-278 city-loc-126)
  (= (road-length city-loc-278 city-loc-126) 18)
  ; 1188,3117 -> 1239,2949
  (road city-loc-126 city-loc-278)
  (= (road-length city-loc-126 city-loc-278) 18)
  ; 1239,2949 -> 1394,2917
  (road city-loc-278 city-loc-189)
  (= (road-length city-loc-278 city-loc-189) 16)
  ; 1394,2917 -> 1239,2949
  (road city-loc-189 city-loc-278)
  (= (road-length city-loc-189 city-loc-278) 16)
  ; 3354,1267 -> 3273,1193
  (road city-loc-279 city-loc-96)
  (= (road-length city-loc-279 city-loc-96) 11)
  ; 3273,1193 -> 3354,1267
  (road city-loc-96 city-loc-279)
  (= (road-length city-loc-96 city-loc-279) 11)
  ; 3354,1267 -> 3371,1131
  (road city-loc-279 city-loc-128)
  (= (road-length city-loc-279 city-loc-128) 14)
  ; 3371,1131 -> 3354,1267
  (road city-loc-128 city-loc-279)
  (= (road-length city-loc-128 city-loc-279) 14)
  ; 3354,1267 -> 3320,1368
  (road city-loc-279 city-loc-231)
  (= (road-length city-loc-279 city-loc-231) 11)
  ; 3320,1368 -> 3354,1267
  (road city-loc-231 city-loc-279)
  (= (road-length city-loc-231 city-loc-279) 11)
  ; 3,85 -> 155,124
  (road city-loc-280 city-loc-114)
  (= (road-length city-loc-280 city-loc-114) 16)
  ; 155,124 -> 3,85
  (road city-loc-114 city-loc-280)
  (= (road-length city-loc-114 city-loc-280) 16)
  ; 1524,2759 -> 1522,2646
  (road city-loc-281 city-loc-7)
  (= (road-length city-loc-281 city-loc-7) 12)
  ; 1522,2646 -> 1524,2759
  (road city-loc-7 city-loc-281)
  (= (road-length city-loc-7 city-loc-281) 12)
  ; 1524,2759 -> 1497,2871
  (road city-loc-281 city-loc-31)
  (= (road-length city-loc-281 city-loc-31) 12)
  ; 1497,2871 -> 1524,2759
  (road city-loc-31 city-loc-281)
  (= (road-length city-loc-31 city-loc-281) 12)
  ; 1524,2759 -> 1625,2669
  (road city-loc-281 city-loc-52)
  (= (road-length city-loc-281 city-loc-52) 14)
  ; 1625,2669 -> 1524,2759
  (road city-loc-52 city-loc-281)
  (= (road-length city-loc-52 city-loc-281) 14)
  ; 1524,2759 -> 1696,2753
  (road city-loc-281 city-loc-245)
  (= (road-length city-loc-281 city-loc-245) 18)
  ; 1696,2753 -> 1524,2759
  (road city-loc-245 city-loc-281)
  (= (road-length city-loc-245 city-loc-281) 18)
  ; 3303,141 -> 3139,145
  (road city-loc-282 city-loc-15)
  (= (road-length city-loc-282 city-loc-15) 17)
  ; 3139,145 -> 3303,141
  (road city-loc-15 city-loc-282)
  (= (road-length city-loc-15 city-loc-282) 17)
  ; 3303,141 -> 3364,26
  (road city-loc-282 city-loc-228)
  (= (road-length city-loc-282 city-loc-228) 13)
  ; 3364,26 -> 3303,141
  (road city-loc-228 city-loc-282)
  (= (road-length city-loc-228 city-loc-282) 13)
  ; 632,1021 -> 513,886
  (road city-loc-283 city-loc-178)
  (= (road-length city-loc-283 city-loc-178) 18)
  ; 513,886 -> 632,1021
  (road city-loc-178 city-loc-283)
  (= (road-length city-loc-178 city-loc-283) 18)
  ; 3000,677 -> 3160,582
  (road city-loc-284 city-loc-37)
  (= (road-length city-loc-284 city-loc-37) 19)
  ; 3160,582 -> 3000,677
  (road city-loc-37 city-loc-284)
  (= (road-length city-loc-37 city-loc-284) 19)
  ; 3000,677 -> 2910,543
  (road city-loc-284 city-loc-103)
  (= (road-length city-loc-284 city-loc-103) 17)
  ; 2910,543 -> 3000,677
  (road city-loc-103 city-loc-284)
  (= (road-length city-loc-103 city-loc-284) 17)
  ; 3000,677 -> 3025,869
  (road city-loc-284 city-loc-142)
  (= (road-length city-loc-284 city-loc-142) 20)
  ; 3025,869 -> 3000,677
  (road city-loc-142 city-loc-284)
  (= (road-length city-loc-142 city-loc-284) 20)
  ; 2815,3110 -> 2908,3240
  (road city-loc-285 city-loc-27)
  (= (road-length city-loc-285 city-loc-27) 16)
  ; 2908,3240 -> 2815,3110
  (road city-loc-27 city-loc-285)
  (= (road-length city-loc-27 city-loc-285) 16)
  ; 2815,3110 -> 2885,2999
  (road city-loc-285 city-loc-82)
  (= (road-length city-loc-285 city-loc-82) 14)
  ; 2885,2999 -> 2815,3110
  (road city-loc-82 city-loc-285)
  (= (road-length city-loc-82 city-loc-285) 14)
  ; 2815,3110 -> 2759,2968
  (road city-loc-285 city-loc-176)
  (= (road-length city-loc-285 city-loc-176) 16)
  ; 2759,2968 -> 2815,3110
  (road city-loc-176 city-loc-285)
  (= (road-length city-loc-176 city-loc-285) 16)
  ; 2606,1828 -> 2755,1738
  (road city-loc-286 city-loc-16)
  (= (road-length city-loc-286 city-loc-16) 18)
  ; 2755,1738 -> 2606,1828
  (road city-loc-16 city-loc-286)
  (= (road-length city-loc-16 city-loc-286) 18)
  ; 2606,1828 -> 2688,1960
  (road city-loc-286 city-loc-43)
  (= (road-length city-loc-286 city-loc-43) 16)
  ; 2688,1960 -> 2606,1828
  (road city-loc-43 city-loc-286)
  (= (road-length city-loc-43 city-loc-286) 16)
  ; 2606,1828 -> 2565,1919
  (road city-loc-286 city-loc-119)
  (= (road-length city-loc-286 city-loc-119) 10)
  ; 2565,1919 -> 2606,1828
  (road city-loc-119 city-loc-286)
  (= (road-length city-loc-119 city-loc-286) 10)
  ; 2606,1828 -> 2474,1791
  (road city-loc-286 city-loc-171)
  (= (road-length city-loc-286 city-loc-171) 14)
  ; 2474,1791 -> 2606,1828
  (road city-loc-171 city-loc-286)
  (= (road-length city-loc-171 city-loc-286) 14)
  ; 715,247 -> 662,98
  (road city-loc-287 city-loc-29)
  (= (road-length city-loc-287 city-loc-29) 16)
  ; 662,98 -> 715,247
  (road city-loc-29 city-loc-287)
  (= (road-length city-loc-29 city-loc-287) 16)
  ; 842,129 -> 662,98
  (road city-loc-288 city-loc-29)
  (= (road-length city-loc-288 city-loc-29) 19)
  ; 662,98 -> 842,129
  (road city-loc-29 city-loc-288)
  (= (road-length city-loc-29 city-loc-288) 19)
  ; 842,129 -> 1032,146
  (road city-loc-288 city-loc-233)
  (= (road-length city-loc-288 city-loc-233) 20)
  ; 1032,146 -> 842,129
  (road city-loc-233 city-loc-288)
  (= (road-length city-loc-233 city-loc-288) 20)
  ; 842,129 -> 715,247
  (road city-loc-288 city-loc-287)
  (= (road-length city-loc-288 city-loc-287) 18)
  ; 715,247 -> 842,129
  (road city-loc-287 city-loc-288)
  (= (road-length city-loc-287 city-loc-288) 18)
  ; 529,1062 -> 479,1160
  (road city-loc-289 city-loc-173)
  (= (road-length city-loc-289 city-loc-173) 11)
  ; 479,1160 -> 529,1062
  (road city-loc-173 city-loc-289)
  (= (road-length city-loc-173 city-loc-289) 11)
  ; 529,1062 -> 513,886
  (road city-loc-289 city-loc-178)
  (= (road-length city-loc-289 city-loc-178) 18)
  ; 513,886 -> 529,1062
  (road city-loc-178 city-loc-289)
  (= (road-length city-loc-178 city-loc-289) 18)
  ; 529,1062 -> 632,1021
  (road city-loc-289 city-loc-283)
  (= (road-length city-loc-289 city-loc-283) 12)
  ; 632,1021 -> 529,1062
  (road city-loc-283 city-loc-289)
  (= (road-length city-loc-283 city-loc-289) 12)
  ; 2881,2624 -> 2794,2456
  (road city-loc-290 city-loc-118)
  (= (road-length city-loc-290 city-loc-118) 19)
  ; 2794,2456 -> 2881,2624
  (road city-loc-118 city-loc-290)
  (= (road-length city-loc-118 city-loc-290) 19)
  ; 2881,2624 -> 2985,2618
  (road city-loc-290 city-loc-172)
  (= (road-length city-loc-290 city-loc-172) 11)
  ; 2985,2618 -> 2881,2624
  (road city-loc-172 city-loc-290)
  (= (road-length city-loc-172 city-loc-290) 11)
  ; 1256,360 -> 1140,488
  (road city-loc-291 city-loc-165)
  (= (road-length city-loc-291 city-loc-165) 18)
  ; 1140,488 -> 1256,360
  (road city-loc-165 city-loc-291)
  (= (road-length city-loc-165 city-loc-291) 18)
  ; 3055,3225 -> 2908,3240
  (road city-loc-292 city-loc-27)
  (= (road-length city-loc-292 city-loc-27) 15)
  ; 2908,3240 -> 3055,3225
  (road city-loc-27 city-loc-292)
  (= (road-length city-loc-27 city-loc-292) 15)
  ; 3055,3225 -> 3015,3323
  (road city-loc-292 city-loc-222)
  (= (road-length city-loc-292 city-loc-222) 11)
  ; 3015,3323 -> 3055,3225
  (road city-loc-222 city-loc-292)
  (= (road-length city-loc-222 city-loc-292) 11)
  ; 1301,2045 -> 1142,1965
  (road city-loc-293 city-loc-87)
  (= (road-length city-loc-293 city-loc-87) 18)
  ; 1142,1965 -> 1301,2045
  (road city-loc-87 city-loc-293)
  (= (road-length city-loc-87 city-loc-293) 18)
  ; 1301,2045 -> 1364,1958
  (road city-loc-293 city-loc-115)
  (= (road-length city-loc-293 city-loc-115) 11)
  ; 1364,1958 -> 1301,2045
  (road city-loc-115 city-loc-293)
  (= (road-length city-loc-115 city-loc-293) 11)
  ; 1301,2045 -> 1288,1887
  (road city-loc-293 city-loc-197)
  (= (road-length city-loc-293 city-loc-197) 16)
  ; 1288,1887 -> 1301,2045
  (road city-loc-197 city-loc-293)
  (= (road-length city-loc-197 city-loc-293) 16)
  ; 1301,2045 -> 1429,2147
  (road city-loc-293 city-loc-203)
  (= (road-length city-loc-293 city-loc-203) 17)
  ; 1429,2147 -> 1301,2045
  (road city-loc-203 city-loc-293)
  (= (road-length city-loc-203 city-loc-293) 17)
  ; 1301,2045 -> 1202,2151
  (road city-loc-293 city-loc-213)
  (= (road-length city-loc-293 city-loc-213) 15)
  ; 1202,2151 -> 1301,2045
  (road city-loc-213 city-loc-293)
  (= (road-length city-loc-213 city-loc-293) 15)
  ; 2618,333 -> 2464,344
  (road city-loc-294 city-loc-67)
  (= (road-length city-loc-294 city-loc-67) 16)
  ; 2464,344 -> 2618,333
  (road city-loc-67 city-loc-294)
  (= (road-length city-loc-67 city-loc-294) 16)
  ; 1034,514 -> 892,638
  (road city-loc-295 city-loc-53)
  (= (road-length city-loc-295 city-loc-53) 19)
  ; 892,638 -> 1034,514
  (road city-loc-53 city-loc-295)
  (= (road-length city-loc-53 city-loc-295) 19)
  ; 1034,514 -> 1140,488
  (road city-loc-295 city-loc-165)
  (= (road-length city-loc-295 city-loc-165) 11)
  ; 1140,488 -> 1034,514
  (road city-loc-165 city-loc-295)
  (= (road-length city-loc-165 city-loc-295) 11)
  ; 1034,514 -> 1068,613
  (road city-loc-295 city-loc-236)
  (= (road-length city-loc-295 city-loc-236) 11)
  ; 1068,613 -> 1034,514
  (road city-loc-236 city-loc-295)
  (= (road-length city-loc-236 city-loc-295) 11)
  ; 1030,2875 -> 937,2729
  (road city-loc-296 city-loc-59)
  (= (road-length city-loc-296 city-loc-59) 18)
  ; 937,2729 -> 1030,2875
  (road city-loc-59 city-loc-296)
  (= (road-length city-loc-59 city-loc-296) 18)
  ; 1030,2875 -> 974,3053
  (road city-loc-296 city-loc-95)
  (= (road-length city-loc-296 city-loc-95) 19)
  ; 974,3053 -> 1030,2875
  (road city-loc-95 city-loc-296)
  (= (road-length city-loc-95 city-loc-296) 19)
  ; 1030,2875 -> 1115,2790
  (road city-loc-296 city-loc-157)
  (= (road-length city-loc-296 city-loc-157) 12)
  ; 1115,2790 -> 1030,2875
  (road city-loc-157 city-loc-296)
  (= (road-length city-loc-157 city-loc-296) 12)
  ; 1030,2875 -> 892,2968
  (road city-loc-296 city-loc-219)
  (= (road-length city-loc-296 city-loc-219) 17)
  ; 892,2968 -> 1030,2875
  (road city-loc-219 city-loc-296)
  (= (road-length city-loc-219 city-loc-296) 17)
  ; 2913,432 -> 2910,543
  (road city-loc-297 city-loc-103)
  (= (road-length city-loc-297 city-loc-103) 12)
  ; 2910,543 -> 2913,432
  (road city-loc-103 city-loc-297)
  (= (road-length city-loc-103 city-loc-297) 12)
  ; 2913,432 -> 2772,522
  (road city-loc-297 city-loc-235)
  (= (road-length city-loc-297 city-loc-235) 17)
  ; 2772,522 -> 2913,432
  (road city-loc-235 city-loc-297)
  (= (road-length city-loc-235 city-loc-297) 17)
  ; 589,1281 -> 601,1413
  (road city-loc-298 city-loc-135)
  (= (road-length city-loc-298 city-loc-135) 14)
  ; 601,1413 -> 589,1281
  (road city-loc-135 city-loc-298)
  (= (road-length city-loc-135 city-loc-298) 14)
  ; 589,1281 -> 479,1160
  (road city-loc-298 city-loc-173)
  (= (road-length city-loc-298 city-loc-173) 17)
  ; 479,1160 -> 589,1281
  (road city-loc-173 city-loc-298)
  (= (road-length city-loc-173 city-loc-298) 17)
  ; 3327,1597 -> 3226,1725
  (road city-loc-299 city-loc-194)
  (= (road-length city-loc-299 city-loc-194) 17)
  ; 3226,1725 -> 3327,1597
  (road city-loc-194 city-loc-299)
  (= (road-length city-loc-194 city-loc-299) 17)
  ; 3327,1597 -> 3228,1541
  (road city-loc-299 city-loc-227)
  (= (road-length city-loc-299 city-loc-227) 12)
  ; 3228,1541 -> 3327,1597
  (road city-loc-227 city-loc-299)
  (= (road-length city-loc-227 city-loc-299) 12)
  ; 587,2894 -> 504,2742
  (road city-loc-300 city-loc-232)
  (= (road-length city-loc-300 city-loc-232) 18)
  ; 504,2742 -> 587,2894
  (road city-loc-232 city-loc-300)
  (= (road-length city-loc-232 city-loc-300) 18)
  ; 587,2894 -> 664,2827
  (road city-loc-300 city-loc-276)
  (= (road-length city-loc-300 city-loc-276) 11)
  ; 664,2827 -> 587,2894
  (road city-loc-276 city-loc-300)
  (= (road-length city-loc-276 city-loc-300) 11)
  ; 2461,1221 -> 2380,1104
  (road city-loc-301 city-loc-12)
  (= (road-length city-loc-301 city-loc-12) 15)
  ; 2380,1104 -> 2461,1221
  (road city-loc-12 city-loc-301)
  (= (road-length city-loc-12 city-loc-301) 15)
  ; 2461,1221 -> 2582,1277
  (road city-loc-301 city-loc-57)
  (= (road-length city-loc-301 city-loc-57) 14)
  ; 2582,1277 -> 2461,1221
  (road city-loc-57 city-loc-301)
  (= (road-length city-loc-57 city-loc-301) 14)
  ; 2461,1221 -> 2314,1207
  (road city-loc-301 city-loc-101)
  (= (road-length city-loc-301 city-loc-101) 15)
  ; 2314,1207 -> 2461,1221
  (road city-loc-101 city-loc-301)
  (= (road-length city-loc-101 city-loc-301) 15)
  ; 1773,675 -> 1601,625
  (road city-loc-302 city-loc-49)
  (= (road-length city-loc-302 city-loc-49) 18)
  ; 1601,625 -> 1773,675
  (road city-loc-49 city-loc-302)
  (= (road-length city-loc-49 city-loc-302) 18)
  ; 327,333 -> 234,410
  (road city-loc-303 city-loc-102)
  (= (road-length city-loc-303 city-loc-102) 13)
  ; 234,410 -> 327,333
  (road city-loc-102 city-loc-303)
  (= (road-length city-loc-102 city-loc-303) 13)
  ; 327,333 -> 514,334
  (road city-loc-303 city-loc-133)
  (= (road-length city-loc-303 city-loc-133) 19)
  ; 514,334 -> 327,333
  (road city-loc-133 city-loc-303)
  (= (road-length city-loc-133 city-loc-303) 19)
  ; 396,2021 -> 482,1927
  (road city-loc-304 city-loc-107)
  (= (road-length city-loc-304 city-loc-107) 13)
  ; 482,1927 -> 396,2021
  (road city-loc-107 city-loc-304)
  (= (road-length city-loc-107 city-loc-304) 13)
  ; 396,2021 -> 547,2127
  (road city-loc-304 city-loc-208)
  (= (road-length city-loc-304 city-loc-208) 19)
  ; 547,2127 -> 396,2021
  (road city-loc-208 city-loc-304)
  (= (road-length city-loc-208 city-loc-304) 19)
  ; 518,2438 -> 598,2554
  (road city-loc-305 city-loc-68)
  (= (road-length city-loc-305 city-loc-68) 15)
  ; 598,2554 -> 518,2438
  (road city-loc-68 city-loc-305)
  (= (road-length city-loc-68 city-loc-305) 15)
  ; 518,2438 -> 347,2521
  (road city-loc-305 city-loc-79)
  (= (road-length city-loc-305 city-loc-79) 19)
  ; 347,2521 -> 518,2438
  (road city-loc-79 city-loc-305)
  (= (road-length city-loc-79 city-loc-305) 19)
  ; 3022,3046 -> 2885,2999
  (road city-loc-306 city-loc-82)
  (= (road-length city-loc-306 city-loc-82) 15)
  ; 2885,2999 -> 3022,3046
  (road city-loc-82 city-loc-306)
  (= (road-length city-loc-82 city-loc-306) 15)
  ; 3022,3046 -> 3055,3225
  (road city-loc-306 city-loc-292)
  (= (road-length city-loc-306 city-loc-292) 19)
  ; 3055,3225 -> 3022,3046
  (road city-loc-292 city-loc-306)
  (= (road-length city-loc-292 city-loc-306) 19)
  ; 3086,948 -> 3025,869
  (road city-loc-307 city-loc-142)
  (= (road-length city-loc-307 city-loc-142) 10)
  ; 3025,869 -> 3086,948
  (road city-loc-142 city-loc-307)
  (= (road-length city-loc-142 city-loc-307) 10)
  ; 1726,1298 -> 1570,1254
  (road city-loc-308 city-loc-54)
  (= (road-length city-loc-308 city-loc-54) 17)
  ; 1570,1254 -> 1726,1298
  (road city-loc-54 city-loc-308)
  (= (road-length city-loc-54 city-loc-308) 17)
  ; 1726,1298 -> 1790,1440
  (road city-loc-308 city-loc-77)
  (= (road-length city-loc-308 city-loc-77) 16)
  ; 1790,1440 -> 1726,1298
  (road city-loc-77 city-loc-308)
  (= (road-length city-loc-77 city-loc-308) 16)
  ; 1726,1298 -> 1820,1172
  (road city-loc-308 city-loc-151)
  (= (road-length city-loc-308 city-loc-151) 16)
  ; 1820,1172 -> 1726,1298
  (road city-loc-151 city-loc-308)
  (= (road-length city-loc-151 city-loc-308) 16)
  ; 1726,1298 -> 1642,1157
  (road city-loc-308 city-loc-243)
  (= (road-length city-loc-308 city-loc-243) 17)
  ; 1642,1157 -> 1726,1298
  (road city-loc-243 city-loc-308)
  (= (road-length city-loc-243 city-loc-308) 17)
  ; 1126,2067 -> 1007,2169
  (road city-loc-309 city-loc-28)
  (= (road-length city-loc-309 city-loc-28) 16)
  ; 1007,2169 -> 1126,2067
  (road city-loc-28 city-loc-309)
  (= (road-length city-loc-28 city-loc-309) 16)
  ; 1126,2067 -> 1142,1965
  (road city-loc-309 city-loc-87)
  (= (road-length city-loc-309 city-loc-87) 11)
  ; 1142,1965 -> 1126,2067
  (road city-loc-87 city-loc-309)
  (= (road-length city-loc-87 city-loc-309) 11)
  ; 1126,2067 -> 1202,2151
  (road city-loc-309 city-loc-213)
  (= (road-length city-loc-309 city-loc-213) 12)
  ; 1202,2151 -> 1126,2067
  (road city-loc-213 city-loc-309)
  (= (road-length city-loc-213 city-loc-309) 12)
  ; 1126,2067 -> 960,2062
  (road city-loc-309 city-loc-248)
  (= (road-length city-loc-309 city-loc-248) 17)
  ; 960,2062 -> 1126,2067
  (road city-loc-248 city-loc-309)
  (= (road-length city-loc-248 city-loc-309) 17)
  ; 1126,2067 -> 1301,2045
  (road city-loc-309 city-loc-293)
  (= (road-length city-loc-309 city-loc-293) 18)
  ; 1301,2045 -> 1126,2067
  (road city-loc-293 city-loc-309)
  (= (road-length city-loc-293 city-loc-309) 18)
  ; 2341,2454 -> 2420,2517
  (road city-loc-310 city-loc-8)
  (= (road-length city-loc-310 city-loc-8) 11)
  ; 2420,2517 -> 2341,2454
  (road city-loc-8 city-loc-310)
  (= (road-length city-loc-8 city-loc-310) 11)
  ; 77,1519 -> 159,1423
  (road city-loc-311 city-loc-56)
  (= (road-length city-loc-311 city-loc-56) 13)
  ; 159,1423 -> 77,1519
  (road city-loc-56 city-loc-311)
  (= (road-length city-loc-56 city-loc-311) 13)
  ; 77,1519 -> 114,1662
  (road city-loc-311 city-loc-75)
  (= (road-length city-loc-311 city-loc-75) 15)
  ; 114,1662 -> 77,1519
  (road city-loc-75 city-loc-311)
  (= (road-length city-loc-75 city-loc-311) 15)
  ; 1313,2220 -> 1218,2263
  (road city-loc-312 city-loc-199)
  (= (road-length city-loc-312 city-loc-199) 11)
  ; 1218,2263 -> 1313,2220
  (road city-loc-199 city-loc-312)
  (= (road-length city-loc-199 city-loc-312) 11)
  ; 1313,2220 -> 1429,2147
  (road city-loc-312 city-loc-203)
  (= (road-length city-loc-312 city-loc-203) 14)
  ; 1429,2147 -> 1313,2220
  (road city-loc-203 city-loc-312)
  (= (road-length city-loc-203 city-loc-312) 14)
  ; 1313,2220 -> 1202,2151
  (road city-loc-312 city-loc-213)
  (= (road-length city-loc-312 city-loc-213) 14)
  ; 1202,2151 -> 1313,2220
  (road city-loc-213 city-loc-312)
  (= (road-length city-loc-213 city-loc-312) 14)
  ; 1313,2220 -> 1301,2045
  (road city-loc-312 city-loc-293)
  (= (road-length city-loc-312 city-loc-293) 18)
  ; 1301,2045 -> 1313,2220
  (road city-loc-293 city-loc-312)
  (= (road-length city-loc-293 city-loc-312) 18)
  ; 2793,2060 -> 2688,1960
  (road city-loc-313 city-loc-43)
  (= (road-length city-loc-313 city-loc-43) 15)
  ; 2688,1960 -> 2793,2060
  (road city-loc-43 city-loc-313)
  (= (road-length city-loc-43 city-loc-313) 15)
  ; 2793,2060 -> 2730,2146
  (road city-loc-313 city-loc-90)
  (= (road-length city-loc-313 city-loc-90) 11)
  ; 2730,2146 -> 2793,2060
  (road city-loc-90 city-loc-313)
  (= (road-length city-loc-90 city-loc-313) 11)
  ; 2793,2060 -> 2934,2071
  (road city-loc-313 city-loc-175)
  (= (road-length city-loc-313 city-loc-175) 15)
  ; 2934,2071 -> 2793,2060
  (road city-loc-175 city-loc-313)
  (= (road-length city-loc-175 city-loc-313) 15)
  ; 819,1212 -> 1005,1163
  (road city-loc-314 city-loc-38)
  (= (road-length city-loc-314 city-loc-38) 20)
  ; 1005,1163 -> 819,1212
  (road city-loc-38 city-loc-314)
  (= (road-length city-loc-38 city-loc-314) 20)
  ; 819,1212 -> 921,1240
  (road city-loc-314 city-loc-234)
  (= (road-length city-loc-314 city-loc-234) 11)
  ; 921,1240 -> 819,1212
  (road city-loc-234 city-loc-314)
  (= (road-length city-loc-234 city-loc-314) 11)
  ; 675,1339 -> 601,1413
  (road city-loc-315 city-loc-135)
  (= (road-length city-loc-315 city-loc-135) 11)
  ; 601,1413 -> 675,1339
  (road city-loc-135 city-loc-315)
  (= (road-length city-loc-135 city-loc-315) 11)
  ; 675,1339 -> 589,1281
  (road city-loc-315 city-loc-298)
  (= (road-length city-loc-315 city-loc-298) 11)
  ; 589,1281 -> 675,1339
  (road city-loc-298 city-loc-315)
  (= (road-length city-loc-298 city-loc-315) 11)
  ; 675,1339 -> 819,1212
  (road city-loc-315 city-loc-314)
  (= (road-length city-loc-315 city-loc-314) 20)
  ; 819,1212 -> 675,1339
  (road city-loc-314 city-loc-315)
  (= (road-length city-loc-314 city-loc-315) 20)
  ; 131,2039 -> 53,2154
  (road city-loc-316 city-loc-89)
  (= (road-length city-loc-316 city-loc-89) 14)
  ; 53,2154 -> 131,2039
  (road city-loc-89 city-loc-316)
  (= (road-length city-loc-89 city-loc-316) 14)
  ; 131,2039 -> 172,1948
  (road city-loc-316 city-loc-268)
  (= (road-length city-loc-316 city-loc-268) 10)
  ; 172,1948 -> 131,2039
  (road city-loc-268 city-loc-316)
  (= (road-length city-loc-268 city-loc-316) 10)
  ; 2175,268 -> 2166,87
  (road city-loc-318 city-loc-32)
  (= (road-length city-loc-318 city-loc-32) 19)
  ; 2166,87 -> 2175,268
  (road city-loc-32 city-loc-318)
  (= (road-length city-loc-32 city-loc-318) 19)
  ; 2175,268 -> 2297,341
  (road city-loc-318 city-loc-41)
  (= (road-length city-loc-318 city-loc-41) 15)
  ; 2297,341 -> 2175,268
  (road city-loc-41 city-loc-318)
  (= (road-length city-loc-41 city-loc-318) 15)
  ; 2235,3084 -> 2404,3163
  (road city-loc-319 city-loc-168)
  (= (road-length city-loc-319 city-loc-168) 19)
  ; 2404,3163 -> 2235,3084
  (road city-loc-168 city-loc-319)
  (= (road-length city-loc-168 city-loc-319) 19)
  ; 2235,3084 -> 2094,2959
  (road city-loc-319 city-loc-241)
  (= (road-length city-loc-319 city-loc-241) 19)
  ; 2094,2959 -> 2235,3084
  (road city-loc-241 city-loc-319)
  (= (road-length city-loc-241 city-loc-319) 19)
  ; 459,1375 -> 403,1525
  (road city-loc-320 city-loc-91)
  (= (road-length city-loc-320 city-loc-91) 16)
  ; 403,1525 -> 459,1375
  (road city-loc-91 city-loc-320)
  (= (road-length city-loc-91 city-loc-320) 16)
  ; 459,1375 -> 601,1413
  (road city-loc-320 city-loc-135)
  (= (road-length city-loc-320 city-loc-135) 15)
  ; 601,1413 -> 459,1375
  (road city-loc-135 city-loc-320)
  (= (road-length city-loc-135 city-loc-320) 15)
  ; 459,1375 -> 589,1281
  (road city-loc-320 city-loc-298)
  (= (road-length city-loc-320 city-loc-298) 16)
  ; 589,1281 -> 459,1375
  (road city-loc-298 city-loc-320)
  (= (road-length city-loc-298 city-loc-320) 16)
  ; 45,2617 -> 136,2679
  (road city-loc-321 city-loc-71)
  (= (road-length city-loc-321 city-loc-71) 11)
  ; 136,2679 -> 45,2617
  (road city-loc-71 city-loc-321)
  (= (road-length city-loc-71 city-loc-321) 11)
  ; 1390,265 -> 1480,169
  (road city-loc-322 city-loc-92)
  (= (road-length city-loc-322 city-loc-92) 14)
  ; 1480,169 -> 1390,265
  (road city-loc-92 city-loc-322)
  (= (road-length city-loc-92 city-loc-322) 14)
  ; 1390,265 -> 1482,370
  (road city-loc-322 city-loc-94)
  (= (road-length city-loc-322 city-loc-94) 14)
  ; 1482,370 -> 1390,265
  (road city-loc-94 city-loc-322)
  (= (road-length city-loc-94 city-loc-322) 14)
  ; 1390,265 -> 1256,360
  (road city-loc-322 city-loc-291)
  (= (road-length city-loc-322 city-loc-291) 17)
  ; 1256,360 -> 1390,265
  (road city-loc-291 city-loc-322)
  (= (road-length city-loc-291 city-loc-322) 17)
  ; 210,309 -> 234,410
  (road city-loc-323 city-loc-102)
  (= (road-length city-loc-323 city-loc-102) 11)
  ; 234,410 -> 210,309
  (road city-loc-102 city-loc-323)
  (= (road-length city-loc-102 city-loc-323) 11)
  ; 210,309 -> 155,124
  (road city-loc-323 city-loc-114)
  (= (road-length city-loc-323 city-loc-114) 20)
  ; 155,124 -> 210,309
  (road city-loc-114 city-loc-323)
  (= (road-length city-loc-114 city-loc-323) 20)
  ; 210,309 -> 327,333
  (road city-loc-323 city-loc-303)
  (= (road-length city-loc-323 city-loc-303) 12)
  ; 327,333 -> 210,309
  (road city-loc-303 city-loc-323)
  (= (road-length city-loc-303 city-loc-323) 12)
  ; 552,2323 -> 705,2223
  (road city-loc-324 city-loc-45)
  (= (road-length city-loc-324 city-loc-45) 19)
  ; 705,2223 -> 552,2323
  (road city-loc-45 city-loc-324)
  (= (road-length city-loc-45 city-loc-324) 19)
  ; 552,2323 -> 447,2238
  (road city-loc-324 city-loc-269)
  (= (road-length city-loc-324 city-loc-269) 14)
  ; 447,2238 -> 552,2323
  (road city-loc-269 city-loc-324)
  (= (road-length city-loc-269 city-loc-324) 14)
  ; 552,2323 -> 518,2438
  (road city-loc-324 city-loc-305)
  (= (road-length city-loc-324 city-loc-305) 12)
  ; 518,2438 -> 552,2323
  (road city-loc-305 city-loc-324)
  (= (road-length city-loc-305 city-loc-324) 12)
  ; 2,1031 -> 101,980
  (road city-loc-325 city-loc-256)
  (= (road-length city-loc-325 city-loc-256) 12)
  ; 101,980 -> 2,1031
  (road city-loc-256 city-loc-325)
  (= (road-length city-loc-256 city-loc-325) 12)
  ; 95,2516 -> 136,2679
  (road city-loc-327 city-loc-71)
  (= (road-length city-loc-327 city-loc-71) 17)
  ; 136,2679 -> 95,2516
  (road city-loc-71 city-loc-327)
  (= (road-length city-loc-71 city-loc-327) 17)
  ; 95,2516 -> 44,2394
  (road city-loc-327 city-loc-212)
  (= (road-length city-loc-327 city-loc-212) 14)
  ; 44,2394 -> 95,2516
  (road city-loc-212 city-loc-327)
  (= (road-length city-loc-212 city-loc-327) 14)
  ; 95,2516 -> 45,2617
  (road city-loc-327 city-loc-321)
  (= (road-length city-loc-327 city-loc-321) 12)
  ; 45,2617 -> 95,2516
  (road city-loc-321 city-loc-327)
  (= (road-length city-loc-321 city-loc-327) 12)
  ; 393,2828 -> 307,2734
  (road city-loc-328 city-loc-4)
  (= (road-length city-loc-328 city-loc-4) 13)
  ; 307,2734 -> 393,2828
  (road city-loc-4 city-loc-328)
  (= (road-length city-loc-4 city-loc-328) 13)
  ; 393,2828 -> 234,2881
  (road city-loc-328 city-loc-129)
  (= (road-length city-loc-328 city-loc-129) 17)
  ; 234,2881 -> 393,2828
  (road city-loc-129 city-loc-328)
  (= (road-length city-loc-129 city-loc-328) 17)
  ; 393,2828 -> 504,2742
  (road city-loc-328 city-loc-232)
  (= (road-length city-loc-328 city-loc-232) 14)
  ; 504,2742 -> 393,2828
  (road city-loc-232 city-loc-328)
  (= (road-length city-loc-232 city-loc-328) 14)
  ; 776,3343 -> 763,3166
  (road city-loc-329 city-loc-74)
  (= (road-length city-loc-329 city-loc-74) 18)
  ; 763,3166 -> 776,3343
  (road city-loc-74 city-loc-329)
  (= (road-length city-loc-74 city-loc-329) 18)
  ; 776,3343 -> 919,3352
  (road city-loc-329 city-loc-93)
  (= (road-length city-loc-329 city-loc-93) 15)
  ; 919,3352 -> 776,3343
  (road city-loc-93 city-loc-329)
  (= (road-length city-loc-93 city-loc-329) 15)
  ; 776,3343 -> 879,3201
  (road city-loc-329 city-loc-240)
  (= (road-length city-loc-329 city-loc-240) 18)
  ; 879,3201 -> 776,3343
  (road city-loc-240 city-loc-329)
  (= (road-length city-loc-240 city-loc-329) 18)
  ; 997,375 -> 1140,488
  (road city-loc-330 city-loc-165)
  (= (road-length city-loc-330 city-loc-165) 19)
  ; 1140,488 -> 997,375
  (road city-loc-165 city-loc-330)
  (= (road-length city-loc-165 city-loc-330) 19)
  ; 997,375 -> 1034,514
  (road city-loc-330 city-loc-295)
  (= (road-length city-loc-330 city-loc-295) 15)
  ; 1034,514 -> 997,375
  (road city-loc-295 city-loc-330)
  (= (road-length city-loc-295 city-loc-330) 15)
  ; 3157,2004 -> 3030,1887
  (road city-loc-331 city-loc-26)
  (= (road-length city-loc-331 city-loc-26) 18)
  ; 3030,1887 -> 3157,2004
  (road city-loc-26 city-loc-331)
  (= (road-length city-loc-26 city-loc-331) 18)
  ; 3157,2004 -> 3270,1967
  (road city-loc-331 city-loc-35)
  (= (road-length city-loc-331 city-loc-35) 12)
  ; 3270,1967 -> 3157,2004
  (road city-loc-35 city-loc-331)
  (= (road-length city-loc-35 city-loc-331) 12)
  ; 3157,2004 -> 3333,2060
  (road city-loc-331 city-loc-100)
  (= (road-length city-loc-331 city-loc-100) 19)
  ; 3333,2060 -> 3157,2004
  (road city-loc-100 city-loc-331)
  (= (road-length city-loc-100 city-loc-331) 19)
  ; 3157,2004 -> 3105,2120
  (road city-loc-331 city-loc-180)
  (= (road-length city-loc-331 city-loc-180) 13)
  ; 3105,2120 -> 3157,2004
  (road city-loc-180 city-loc-331)
  (= (road-length city-loc-180 city-loc-331) 13)
  ; 2518,1406 -> 2582,1277
  (road city-loc-332 city-loc-57)
  (= (road-length city-loc-332 city-loc-57) 15)
  ; 2582,1277 -> 2518,1406
  (road city-loc-57 city-loc-332)
  (= (road-length city-loc-57 city-loc-332) 15)
  ; 2518,1406 -> 2457,1577
  (road city-loc-332 city-loc-201)
  (= (road-length city-loc-332 city-loc-201) 19)
  ; 2457,1577 -> 2518,1406
  (road city-loc-201 city-loc-332)
  (= (road-length city-loc-201 city-loc-332) 19)
  ; 2518,1406 -> 2379,1440
  (road city-loc-332 city-loc-273)
  (= (road-length city-loc-332 city-loc-273) 15)
  ; 2379,1440 -> 2518,1406
  (road city-loc-273 city-loc-332)
  (= (road-length city-loc-273 city-loc-332) 15)
  ; 2518,1406 -> 2461,1221
  (road city-loc-332 city-loc-301)
  (= (road-length city-loc-332 city-loc-301) 20)
  ; 2461,1221 -> 2518,1406
  (road city-loc-301 city-loc-332)
  (= (road-length city-loc-301 city-loc-332) 20)
  ; 415,511 -> 361,660
  (road city-loc-333 city-loc-251)
  (= (road-length city-loc-333 city-loc-251) 16)
  ; 361,660 -> 415,511
  (road city-loc-251 city-loc-333)
  (= (road-length city-loc-251 city-loc-333) 16)
  ; 1575,2061 -> 1661,2214
  (road city-loc-334 city-loc-98)
  (= (road-length city-loc-334 city-loc-98) 18)
  ; 1661,2214 -> 1575,2061
  (road city-loc-98 city-loc-334)
  (= (road-length city-loc-98 city-loc-334) 18)
  ; 1575,2061 -> 1651,1920
  (road city-loc-334 city-loc-136)
  (= (road-length city-loc-334 city-loc-136) 16)
  ; 1651,1920 -> 1575,2061
  (road city-loc-136 city-loc-334)
  (= (road-length city-loc-136 city-loc-334) 16)
  ; 1575,2061 -> 1429,2147
  (road city-loc-334 city-loc-203)
  (= (road-length city-loc-334 city-loc-203) 17)
  ; 1429,2147 -> 1575,2061
  (road city-loc-203 city-loc-334)
  (= (road-length city-loc-203 city-loc-334) 17)
  ; 2590,2244 -> 2730,2146
  (road city-loc-335 city-loc-90)
  (= (road-length city-loc-335 city-loc-90) 18)
  ; 2730,2146 -> 2590,2244
  (road city-loc-90 city-loc-335)
  (= (road-length city-loc-90 city-loc-335) 18)
  ; 2590,2244 -> 2772,2268
  (road city-loc-335 city-loc-237)
  (= (road-length city-loc-335 city-loc-237) 19)
  ; 2772,2268 -> 2590,2244
  (road city-loc-237 city-loc-335)
  (= (road-length city-loc-237 city-loc-335) 19)
  ; 2590,2244 -> 2468,2101
  (road city-loc-335 city-loc-272)
  (= (road-length city-loc-335 city-loc-272) 19)
  ; 2468,2101 -> 2590,2244
  (road city-loc-272 city-loc-335)
  (= (road-length city-loc-272 city-loc-335) 19)
  ; 3153,2464 -> 2978,2392
  (road city-loc-336 city-loc-70)
  (= (road-length city-loc-336 city-loc-70) 19)
  ; 2978,2392 -> 3153,2464
  (road city-loc-70 city-loc-336)
  (= (road-length city-loc-70 city-loc-336) 19)
  ; 2894,2485 -> 2978,2392
  (road city-loc-337 city-loc-70)
  (= (road-length city-loc-337 city-loc-70) 13)
  ; 2978,2392 -> 2894,2485
  (road city-loc-70 city-loc-337)
  (= (road-length city-loc-70 city-loc-337) 13)
  ; 2894,2485 -> 2794,2456
  (road city-loc-337 city-loc-118)
  (= (road-length city-loc-337 city-loc-118) 11)
  ; 2794,2456 -> 2894,2485
  (road city-loc-118 city-loc-337)
  (= (road-length city-loc-118 city-loc-337) 11)
  ; 2894,2485 -> 2985,2618
  (road city-loc-337 city-loc-172)
  (= (road-length city-loc-337 city-loc-172) 17)
  ; 2985,2618 -> 2894,2485
  (road city-loc-172 city-loc-337)
  (= (road-length city-loc-172 city-loc-337) 17)
  ; 2894,2485 -> 2881,2624
  (road city-loc-337 city-loc-290)
  (= (road-length city-loc-337 city-loc-290) 14)
  ; 2881,2624 -> 2894,2485
  (road city-loc-290 city-loc-337)
  (= (road-length city-loc-290 city-loc-337) 14)
  ; 83,2912 -> 234,2881
  (road city-loc-338 city-loc-129)
  (= (road-length city-loc-338 city-loc-129) 16)
  ; 234,2881 -> 83,2912
  (road city-loc-129 city-loc-338)
  (= (road-length city-loc-129 city-loc-338) 16)
  ; 83,2912 -> 182,3007
  (road city-loc-338 city-loc-204)
  (= (road-length city-loc-338 city-loc-204) 14)
  ; 182,3007 -> 83,2912
  (road city-loc-204 city-loc-338)
  (= (road-length city-loc-204 city-loc-338) 14)
  ; 429,2608 -> 307,2734
  (road city-loc-339 city-loc-4)
  (= (road-length city-loc-339 city-loc-4) 18)
  ; 307,2734 -> 429,2608
  (road city-loc-4 city-loc-339)
  (= (road-length city-loc-4 city-loc-339) 18)
  ; 429,2608 -> 598,2554
  (road city-loc-339 city-loc-68)
  (= (road-length city-loc-339 city-loc-68) 18)
  ; 598,2554 -> 429,2608
  (road city-loc-68 city-loc-339)
  (= (road-length city-loc-68 city-loc-339) 18)
  ; 429,2608 -> 347,2521
  (road city-loc-339 city-loc-79)
  (= (road-length city-loc-339 city-loc-79) 12)
  ; 347,2521 -> 429,2608
  (road city-loc-79 city-loc-339)
  (= (road-length city-loc-79 city-loc-339) 12)
  ; 429,2608 -> 504,2742
  (road city-loc-339 city-loc-232)
  (= (road-length city-loc-339 city-loc-232) 16)
  ; 504,2742 -> 429,2608
  (road city-loc-232 city-loc-339)
  (= (road-length city-loc-232 city-loc-339) 16)
  ; 429,2608 -> 518,2438
  (road city-loc-339 city-loc-305)
  (= (road-length city-loc-339 city-loc-305) 20)
  ; 518,2438 -> 429,2608
  (road city-loc-305 city-loc-339)
  (= (road-length city-loc-305 city-loc-339) 20)
  ; 343,138 -> 509,180
  (road city-loc-340 city-loc-73)
  (= (road-length city-loc-340 city-loc-73) 18)
  ; 509,180 -> 343,138
  (road city-loc-73 city-loc-340)
  (= (road-length city-loc-73 city-loc-340) 18)
  ; 343,138 -> 155,124
  (road city-loc-340 city-loc-114)
  (= (road-length city-loc-340 city-loc-114) 19)
  ; 155,124 -> 343,138
  (road city-loc-114 city-loc-340)
  (= (road-length city-loc-114 city-loc-340) 19)
  ; 3224,3217 -> 3290,3336
  (road city-loc-341 city-loc-153)
  (= (road-length city-loc-341 city-loc-153) 14)
  ; 3290,3336 -> 3224,3217
  (road city-loc-153 city-loc-341)
  (= (road-length city-loc-153 city-loc-341) 14)
  ; 3224,3217 -> 3055,3225
  (road city-loc-341 city-loc-292)
  (= (road-length city-loc-341 city-loc-292) 17)
  ; 3055,3225 -> 3224,3217
  (road city-loc-292 city-loc-341)
  (= (road-length city-loc-292 city-loc-341) 17)
  ; 3331,3185 -> 3290,3336
  (road city-loc-342 city-loc-153)
  (= (road-length city-loc-342 city-loc-153) 16)
  ; 3290,3336 -> 3331,3185
  (road city-loc-153 city-loc-342)
  (= (road-length city-loc-153 city-loc-342) 16)
  ; 3331,3185 -> 3224,3217
  (road city-loc-342 city-loc-341)
  (= (road-length city-loc-342 city-loc-341) 12)
  ; 3224,3217 -> 3331,3185
  (road city-loc-341 city-loc-342)
  (= (road-length city-loc-341 city-loc-342) 12)
  ; 753,1983 -> 866,1867
  (road city-loc-343 city-loc-21)
  (= (road-length city-loc-343 city-loc-21) 17)
  ; 866,1867 -> 753,1983
  (road city-loc-21 city-loc-343)
  (= (road-length city-loc-21 city-loc-343) 17)
  ; 1618,3154 -> 1658,3007
  (road city-loc-344 city-loc-186)
  (= (road-length city-loc-344 city-loc-186) 16)
  ; 1658,3007 -> 1618,3154
  (road city-loc-186 city-loc-344)
  (= (road-length city-loc-186 city-loc-344) 16)
  ; 1618,3154 -> 1513,3306
  (road city-loc-344 city-loc-188)
  (= (road-length city-loc-344 city-loc-188) 19)
  ; 1513,3306 -> 1618,3154
  (road city-loc-188 city-loc-344)
  (= (road-length city-loc-188 city-loc-344) 19)
  ; 626,2723 -> 733,2703
  (road city-loc-345 city-loc-5)
  (= (road-length city-loc-345 city-loc-5) 11)
  ; 733,2703 -> 626,2723
  (road city-loc-5 city-loc-345)
  (= (road-length city-loc-5 city-loc-345) 11)
  ; 626,2723 -> 598,2554
  (road city-loc-345 city-loc-68)
  (= (road-length city-loc-345 city-loc-68) 18)
  ; 598,2554 -> 626,2723
  (road city-loc-68 city-loc-345)
  (= (road-length city-loc-68 city-loc-345) 18)
  ; 626,2723 -> 504,2742
  (road city-loc-345 city-loc-232)
  (= (road-length city-loc-345 city-loc-232) 13)
  ; 504,2742 -> 626,2723
  (road city-loc-232 city-loc-345)
  (= (road-length city-loc-232 city-loc-345) 13)
  ; 626,2723 -> 664,2827
  (road city-loc-345 city-loc-276)
  (= (road-length city-loc-345 city-loc-276) 12)
  ; 664,2827 -> 626,2723
  (road city-loc-276 city-loc-345)
  (= (road-length city-loc-276 city-loc-345) 12)
  ; 626,2723 -> 587,2894
  (road city-loc-345 city-loc-300)
  (= (road-length city-loc-345 city-loc-300) 18)
  ; 587,2894 -> 626,2723
  (road city-loc-300 city-loc-345)
  (= (road-length city-loc-300 city-loc-345) 18)
  ; 2095,1634 -> 1973,1660
  (road city-loc-346 city-loc-1)
  (= (road-length city-loc-346 city-loc-1) 13)
  ; 1973,1660 -> 2095,1634
  (road city-loc-1 city-loc-346)
  (= (road-length city-loc-1 city-loc-346) 13)
  ; 2433,999 -> 2380,1104
  (road city-loc-347 city-loc-12)
  (= (road-length city-loc-347 city-loc-12) 12)
  ; 2380,1104 -> 2433,999
  (road city-loc-12 city-loc-347)
  (= (road-length city-loc-12 city-loc-347) 12)
  ; 2433,999 -> 2362,823
  (road city-loc-347 city-loc-177)
  (= (road-length city-loc-347 city-loc-177) 19)
  ; 2362,823 -> 2433,999
  (road city-loc-177 city-loc-347)
  (= (road-length city-loc-177 city-loc-347) 19)
  ; 2433,999 -> 2472,833
  (road city-loc-347 city-loc-218)
  (= (road-length city-loc-347 city-loc-218) 18)
  ; 2472,833 -> 2433,999
  (road city-loc-218 city-loc-347)
  (= (road-length city-loc-218 city-loc-347) 18)
  ; 883,2503 -> 1077,2488
  (road city-loc-348 city-loc-84)
  (= (road-length city-loc-348 city-loc-84) 20)
  ; 1077,2488 -> 883,2503
  (road city-loc-84 city-loc-348)
  (= (road-length city-loc-84 city-loc-348) 20)
  ; 883,2503 -> 987,2416
  (road city-loc-348 city-loc-148)
  (= (road-length city-loc-348 city-loc-148) 14)
  ; 987,2416 -> 883,2503
  (road city-loc-148 city-loc-348)
  (= (road-length city-loc-148 city-loc-348) 14)
  ; 2117,2589 -> 1936,2538
  (road city-loc-349 city-loc-24)
  (= (road-length city-loc-349 city-loc-24) 19)
  ; 1936,2538 -> 2117,2589
  (road city-loc-24 city-loc-349)
  (= (road-length city-loc-24 city-loc-349) 19)
  ; 2117,2589 -> 2138,2477
  (road city-loc-349 city-loc-116)
  (= (road-length city-loc-349 city-loc-116) 12)
  ; 2138,2477 -> 2117,2589
  (road city-loc-116 city-loc-349)
  (= (road-length city-loc-116 city-loc-349) 12)
  ; 2117,2589 -> 2188,2677
  (road city-loc-349 city-loc-244)
  (= (road-length city-loc-349 city-loc-244) 12)
  ; 2188,2677 -> 2117,2589
  (road city-loc-244 city-loc-349)
  (= (road-length city-loc-244 city-loc-349) 12)
  ; 1310,1178 -> 1135,1092
  (road city-loc-350 city-loc-156)
  (= (road-length city-loc-350 city-loc-156) 20)
  ; 1135,1092 -> 1310,1178
  (road city-loc-156 city-loc-350)
  (= (road-length city-loc-156 city-loc-350) 20)
  ; 1310,1178 -> 1171,1290
  (road city-loc-350 city-loc-200)
  (= (road-length city-loc-350 city-loc-200) 18)
  ; 1171,1290 -> 1310,1178
  (road city-loc-200 city-loc-350)
  (= (road-length city-loc-200 city-loc-350) 18)
  ; 1310,1178 -> 1286,1283
  (road city-loc-350 city-loc-247)
  (= (road-length city-loc-350 city-loc-247) 11)
  ; 1286,1283 -> 1310,1178
  (road city-loc-247 city-loc-350)
  (= (road-length city-loc-247 city-loc-350) 11)
  ; 3075,1797 -> 3030,1887
  (road city-loc-351 city-loc-26)
  (= (road-length city-loc-351 city-loc-26) 11)
  ; 3030,1887 -> 3075,1797
  (road city-loc-26 city-loc-351)
  (= (road-length city-loc-26 city-loc-351) 11)
  ; 3075,1797 -> 2898,1839
  (road city-loc-351 city-loc-33)
  (= (road-length city-loc-351 city-loc-33) 19)
  ; 2898,1839 -> 3075,1797
  (road city-loc-33 city-loc-351)
  (= (road-length city-loc-33 city-loc-351) 19)
  ; 3075,1797 -> 3226,1725
  (road city-loc-351 city-loc-194)
  (= (road-length city-loc-351 city-loc-194) 17)
  ; 3226,1725 -> 3075,1797
  (road city-loc-194 city-loc-351)
  (= (road-length city-loc-194 city-loc-351) 17)
  ; 2669,1682 -> 2755,1738
  (road city-loc-352 city-loc-16)
  (= (road-length city-loc-352 city-loc-16) 11)
  ; 2755,1738 -> 2669,1682
  (road city-loc-16 city-loc-352)
  (= (road-length city-loc-16 city-loc-352) 11)
  ; 2669,1682 -> 2606,1828
  (road city-loc-352 city-loc-286)
  (= (road-length city-loc-352 city-loc-286) 16)
  ; 2606,1828 -> 2669,1682
  (road city-loc-286 city-loc-352)
  (= (road-length city-loc-286 city-loc-352) 16)
  ; 118,235 -> 155,124
  (road city-loc-353 city-loc-114)
  (= (road-length city-loc-353 city-loc-114) 12)
  ; 155,124 -> 118,235
  (road city-loc-114 city-loc-353)
  (= (road-length city-loc-114 city-loc-353) 12)
  ; 118,235 -> 3,85
  (road city-loc-353 city-loc-280)
  (= (road-length city-loc-353 city-loc-280) 19)
  ; 3,85 -> 118,235
  (road city-loc-280 city-loc-353)
  (= (road-length city-loc-280 city-loc-353) 19)
  ; 118,235 -> 210,309
  (road city-loc-353 city-loc-323)
  (= (road-length city-loc-353 city-loc-323) 12)
  ; 210,309 -> 118,235
  (road city-loc-323 city-loc-353)
  (= (road-length city-loc-323 city-loc-353) 12)
  ; 1894,1483 -> 1973,1660
  (road city-loc-354 city-loc-1)
  (= (road-length city-loc-354 city-loc-1) 20)
  ; 1973,1660 -> 1894,1483
  (road city-loc-1 city-loc-354)
  (= (road-length city-loc-1 city-loc-354) 20)
  ; 1894,1483 -> 1997,1341
  (road city-loc-354 city-loc-61)
  (= (road-length city-loc-354 city-loc-61) 18)
  ; 1997,1341 -> 1894,1483
  (road city-loc-61 city-loc-354)
  (= (road-length city-loc-61 city-loc-354) 18)
  ; 1894,1483 -> 1790,1440
  (road city-loc-354 city-loc-77)
  (= (road-length city-loc-354 city-loc-77) 12)
  ; 1790,1440 -> 1894,1483
  (road city-loc-77 city-loc-354)
  (= (road-length city-loc-77 city-loc-354) 12)
  ; 1894,1483 -> 1996,1444
  (road city-loc-354 city-loc-159)
  (= (road-length city-loc-354 city-loc-159) 11)
  ; 1996,1444 -> 1894,1483
  (road city-loc-159 city-loc-354)
  (= (road-length city-loc-159 city-loc-354) 11)
  ; 1869,610 -> 2052,646
  (road city-loc-355 city-loc-205)
  (= (road-length city-loc-355 city-loc-205) 19)
  ; 2052,646 -> 1869,610
  (road city-loc-205 city-loc-355)
  (= (road-length city-loc-205 city-loc-355) 19)
  ; 1869,610 -> 1961,547
  (road city-loc-355 city-loc-217)
  (= (road-length city-loc-355 city-loc-217) 12)
  ; 1961,547 -> 1869,610
  (road city-loc-217 city-loc-355)
  (= (road-length city-loc-217 city-loc-355) 12)
  ; 1869,610 -> 1773,675
  (road city-loc-355 city-loc-302)
  (= (road-length city-loc-355 city-loc-302) 12)
  ; 1773,675 -> 1869,610
  (road city-loc-302 city-loc-355)
  (= (road-length city-loc-302 city-loc-355) 12)
  ; 1772,1656 -> 1680,1817
  (road city-loc-356 city-loc-112)
  (= (road-length city-loc-356 city-loc-112) 19)
  ; 1680,1817 -> 1772,1656
  (road city-loc-112 city-loc-356)
  (= (road-length city-loc-112 city-loc-356) 19)
  ; 1772,1656 -> 1866,1737
  (road city-loc-356 city-loc-140)
  (= (road-length city-loc-356 city-loc-140) 13)
  ; 1866,1737 -> 1772,1656
  (road city-loc-140 city-loc-356)
  (= (road-length city-loc-140 city-loc-356) 13)
  ; 3365,1700 -> 3316,1814
  (road city-loc-357 city-loc-55)
  (= (road-length city-loc-357 city-loc-55) 13)
  ; 3316,1814 -> 3365,1700
  (road city-loc-55 city-loc-357)
  (= (road-length city-loc-55 city-loc-357) 13)
  ; 3365,1700 -> 3226,1725
  (road city-loc-357 city-loc-194)
  (= (road-length city-loc-357 city-loc-194) 15)
  ; 3226,1725 -> 3365,1700
  (road city-loc-194 city-loc-357)
  (= (road-length city-loc-194 city-loc-357) 15)
  ; 3365,1700 -> 3327,1597
  (road city-loc-357 city-loc-299)
  (= (road-length city-loc-357 city-loc-299) 11)
  ; 3327,1597 -> 3365,1700
  (road city-loc-299 city-loc-357)
  (= (road-length city-loc-299 city-loc-357) 11)
  ; 2151,1188 -> 2254,1109
  (road city-loc-359 city-loc-11)
  (= (road-length city-loc-359 city-loc-11) 13)
  ; 2254,1109 -> 2151,1188
  (road city-loc-11 city-loc-359)
  (= (road-length city-loc-11 city-loc-359) 13)
  ; 2151,1188 -> 2314,1207
  (road city-loc-359 city-loc-101)
  (= (road-length city-loc-359 city-loc-101) 17)
  ; 2314,1207 -> 2151,1188
  (road city-loc-101 city-loc-359)
  (= (road-length city-loc-101 city-loc-359) 17)
  ; 2151,1188 -> 2093,1014
  (road city-loc-359 city-loc-255)
  (= (road-length city-loc-359 city-loc-255) 19)
  ; 2093,1014 -> 2151,1188
  (road city-loc-255 city-loc-359)
  (= (road-length city-loc-255 city-loc-359) 19)
  ; 243,2184 -> 53,2154
  (road city-loc-360 city-loc-89)
  (= (road-length city-loc-360 city-loc-89) 20)
  ; 53,2154 -> 243,2184
  (road city-loc-89 city-loc-360)
  (= (road-length city-loc-89 city-loc-360) 20)
  ; 243,2184 -> 260,2362
  (road city-loc-360 city-loc-214)
  (= (road-length city-loc-360 city-loc-214) 18)
  ; 260,2362 -> 243,2184
  (road city-loc-214 city-loc-360)
  (= (road-length city-loc-214 city-loc-360) 18)
  ; 243,2184 -> 203,2278
  (road city-loc-360 city-loc-259)
  (= (road-length city-loc-360 city-loc-259) 11)
  ; 203,2278 -> 243,2184
  (road city-loc-259 city-loc-360)
  (= (road-length city-loc-259 city-loc-360) 11)
  ; 243,2184 -> 131,2039
  (road city-loc-360 city-loc-316)
  (= (road-length city-loc-360 city-loc-316) 19)
  ; 131,2039 -> 243,2184
  (road city-loc-316 city-loc-360)
  (= (road-length city-loc-316 city-loc-360) 19)
  ; 318,3315 -> 414,3352
  (road city-loc-361 city-loc-326)
  (= (road-length city-loc-361 city-loc-326) 11)
  ; 414,3352 -> 318,3315
  (road city-loc-326 city-loc-361)
  (= (road-length city-loc-326 city-loc-361) 11)
  ; 2456,2637 -> 2420,2517
  (road city-loc-362 city-loc-8)
  (= (road-length city-loc-362 city-loc-8) 13)
  ; 2420,2517 -> 2456,2637
  (road city-loc-8 city-loc-362)
  (= (road-length city-loc-8 city-loc-362) 13)
  ; 2456,2637 -> 2560,2651
  (road city-loc-362 city-loc-72)
  (= (road-length city-loc-362 city-loc-72) 11)
  ; 2560,2651 -> 2456,2637
  (road city-loc-72 city-loc-362)
  (= (road-length city-loc-72 city-loc-362) 11)
  ; 2456,2637 -> 2596,2558
  (road city-loc-362 city-loc-207)
  (= (road-length city-loc-362 city-loc-207) 17)
  ; 2596,2558 -> 2456,2637
  (road city-loc-207 city-loc-362)
  (= (road-length city-loc-207 city-loc-362) 17)
  ; 1910,752 -> 1975,883
  (road city-loc-363 city-loc-184)
  (= (road-length city-loc-363 city-loc-184) 15)
  ; 1975,883 -> 1910,752
  (road city-loc-184 city-loc-363)
  (= (road-length city-loc-184 city-loc-363) 15)
  ; 1910,752 -> 2052,646
  (road city-loc-363 city-loc-205)
  (= (road-length city-loc-363 city-loc-205) 18)
  ; 2052,646 -> 1910,752
  (road city-loc-205 city-loc-363)
  (= (road-length city-loc-205 city-loc-363) 18)
  ; 1910,752 -> 1773,675
  (road city-loc-363 city-loc-302)
  (= (road-length city-loc-363 city-loc-302) 16)
  ; 1773,675 -> 1910,752
  (road city-loc-302 city-loc-363)
  (= (road-length city-loc-302 city-loc-363) 16)
  ; 1910,752 -> 1869,610
  (road city-loc-363 city-loc-355)
  (= (road-length city-loc-363 city-loc-355) 15)
  ; 1869,610 -> 1910,752
  (road city-loc-355 city-loc-363)
  (= (road-length city-loc-355 city-loc-363) 15)
  ; 27,1156 -> 134,1214
  (road city-loc-364 city-loc-195)
  (= (road-length city-loc-364 city-loc-195) 13)
  ; 134,1214 -> 27,1156
  (road city-loc-195 city-loc-364)
  (= (road-length city-loc-195 city-loc-364) 13)
  ; 27,1156 -> 101,980
  (road city-loc-364 city-loc-256)
  (= (road-length city-loc-364 city-loc-256) 20)
  ; 101,980 -> 27,1156
  (road city-loc-256 city-loc-364)
  (= (road-length city-loc-256 city-loc-364) 20)
  ; 27,1156 -> 2,1031
  (road city-loc-364 city-loc-325)
  (= (road-length city-loc-364 city-loc-325) 13)
  ; 2,1031 -> 27,1156
  (road city-loc-325 city-loc-364)
  (= (road-length city-loc-325 city-loc-364) 13)
  ; 3004,129 -> 3139,145
  (road city-loc-365 city-loc-15)
  (= (road-length city-loc-365 city-loc-15) 14)
  ; 3139,145 -> 3004,129
  (road city-loc-15 city-loc-365)
  (= (road-length city-loc-15 city-loc-365) 14)
  ; 3004,129 -> 2980,238
  (road city-loc-365 city-loc-85)
  (= (road-length city-loc-365 city-loc-85) 12)
  ; 2980,238 -> 3004,129
  (road city-loc-85 city-loc-365)
  (= (road-length city-loc-85 city-loc-365) 12)
  ; 3004,129 -> 2908,166
  (road city-loc-365 city-loc-226)
  (= (road-length city-loc-365 city-loc-226) 11)
  ; 2908,166 -> 3004,129
  (road city-loc-226 city-loc-365)
  (= (road-length city-loc-226 city-loc-365) 11)
  ; 843,2130 -> 1007,2169
  (road city-loc-366 city-loc-28)
  (= (road-length city-loc-366 city-loc-28) 17)
  ; 1007,2169 -> 843,2130
  (road city-loc-28 city-loc-366)
  (= (road-length city-loc-28 city-loc-366) 17)
  ; 843,2130 -> 705,2223
  (road city-loc-366 city-loc-45)
  (= (road-length city-loc-366 city-loc-45) 17)
  ; 705,2223 -> 843,2130
  (road city-loc-45 city-loc-366)
  (= (road-length city-loc-45 city-loc-366) 17)
  ; 843,2130 -> 865,2284
  (road city-loc-366 city-loc-139)
  (= (road-length city-loc-366 city-loc-139) 16)
  ; 865,2284 -> 843,2130
  (road city-loc-139 city-loc-366)
  (= (road-length city-loc-139 city-loc-366) 16)
  ; 843,2130 -> 960,2062
  (road city-loc-366 city-loc-248)
  (= (road-length city-loc-366 city-loc-248) 14)
  ; 960,2062 -> 843,2130
  (road city-loc-248 city-loc-366)
  (= (road-length city-loc-248 city-loc-366) 14)
  ; 843,2130 -> 753,1983
  (road city-loc-366 city-loc-343)
  (= (road-length city-loc-366 city-loc-343) 18)
  ; 753,1983 -> 843,2130
  (road city-loc-343 city-loc-366)
  (= (road-length city-loc-343 city-loc-366) 18)
  ; 2241,2561 -> 2420,2517
  (road city-loc-367 city-loc-8)
  (= (road-length city-loc-367 city-loc-8) 19)
  ; 2420,2517 -> 2241,2561
  (road city-loc-8 city-loc-367)
  (= (road-length city-loc-8 city-loc-367) 19)
  ; 2241,2561 -> 2138,2477
  (road city-loc-367 city-loc-116)
  (= (road-length city-loc-367 city-loc-116) 14)
  ; 2138,2477 -> 2241,2561
  (road city-loc-116 city-loc-367)
  (= (road-length city-loc-116 city-loc-367) 14)
  ; 2241,2561 -> 2188,2677
  (road city-loc-367 city-loc-244)
  (= (road-length city-loc-367 city-loc-244) 13)
  ; 2188,2677 -> 2241,2561
  (road city-loc-244 city-loc-367)
  (= (road-length city-loc-244 city-loc-367) 13)
  ; 2241,2561 -> 2341,2454
  (road city-loc-367 city-loc-310)
  (= (road-length city-loc-367 city-loc-310) 15)
  ; 2341,2454 -> 2241,2561
  (road city-loc-310 city-loc-367)
  (= (road-length city-loc-310 city-loc-367) 15)
  ; 2241,2561 -> 2117,2589
  (road city-loc-367 city-loc-349)
  (= (road-length city-loc-367 city-loc-349) 13)
  ; 2117,2589 -> 2241,2561
  (road city-loc-349 city-loc-367)
  (= (road-length city-loc-349 city-loc-367) 13)
  ; 253,1565 -> 159,1423
  (road city-loc-368 city-loc-56)
  (= (road-length city-loc-368 city-loc-56) 17)
  ; 159,1423 -> 253,1565
  (road city-loc-56 city-loc-368)
  (= (road-length city-loc-56 city-loc-368) 17)
  ; 253,1565 -> 114,1662
  (road city-loc-368 city-loc-75)
  (= (road-length city-loc-368 city-loc-75) 17)
  ; 114,1662 -> 253,1565
  (road city-loc-75 city-loc-368)
  (= (road-length city-loc-75 city-loc-368) 17)
  ; 253,1565 -> 403,1525
  (road city-loc-368 city-loc-91)
  (= (road-length city-loc-368 city-loc-91) 16)
  ; 403,1525 -> 253,1565
  (road city-loc-91 city-loc-368)
  (= (road-length city-loc-91 city-loc-368) 16)
  ; 253,1565 -> 77,1519
  (road city-loc-368 city-loc-311)
  (= (road-length city-loc-368 city-loc-311) 19)
  ; 77,1519 -> 253,1565
  (road city-loc-311 city-loc-368)
  (= (road-length city-loc-311 city-loc-368) 19)
  ; 1979,1788 -> 1973,1660
  (road city-loc-369 city-loc-1)
  (= (road-length city-loc-369 city-loc-1) 13)
  ; 1973,1660 -> 1979,1788
  (road city-loc-1 city-loc-369)
  (= (road-length city-loc-1 city-loc-369) 13)
  ; 1979,1788 -> 1866,1737
  (road city-loc-369 city-loc-140)
  (= (road-length city-loc-369 city-loc-140) 13)
  ; 1866,1737 -> 1979,1788
  (road city-loc-140 city-loc-369)
  (= (road-length city-loc-140 city-loc-369) 13)
  ; 1979,1788 -> 2095,1634
  (road city-loc-369 city-loc-346)
  (= (road-length city-loc-369 city-loc-346) 20)
  ; 2095,1634 -> 1979,1788
  (road city-loc-346 city-loc-369)
  (= (road-length city-loc-346 city-loc-369) 20)
  ; 2895,1507 -> 2984,1418
  (road city-loc-370 city-loc-42)
  (= (road-length city-loc-370 city-loc-42) 13)
  ; 2984,1418 -> 2895,1507
  (road city-loc-42 city-loc-370)
  (= (road-length city-loc-42 city-loc-370) 13)
  ; 2895,1507 -> 2908,1334
  (road city-loc-370 city-loc-149)
  (= (road-length city-loc-370 city-loc-149) 18)
  ; 2908,1334 -> 2895,1507
  (road city-loc-149 city-loc-370)
  (= (road-length city-loc-149 city-loc-370) 18)
  ; 2895,1507 -> 3082,1518
  (road city-loc-370 city-loc-160)
  (= (road-length city-loc-370 city-loc-160) 19)
  ; 3082,1518 -> 2895,1507
  (road city-loc-160 city-loc-370)
  (= (road-length city-loc-160 city-loc-370) 19)
  ; 2895,1507 -> 2770,1489
  (road city-loc-370 city-loc-166)
  (= (road-length city-loc-370 city-loc-166) 13)
  ; 2770,1489 -> 2895,1507
  (road city-loc-166 city-loc-370)
  (= (road-length city-loc-166 city-loc-370) 13)
  ; 3135,35 -> 3139,145
  (road city-loc-371 city-loc-15)
  (= (road-length city-loc-371 city-loc-15) 11)
  ; 3139,145 -> 3135,35
  (road city-loc-15 city-loc-371)
  (= (road-length city-loc-15 city-loc-371) 11)
  ; 3135,35 -> 3004,129
  (road city-loc-371 city-loc-365)
  (= (road-length city-loc-371 city-loc-365) 17)
  ; 3004,129 -> 3135,35
  (road city-loc-365 city-loc-371)
  (= (road-length city-loc-365 city-loc-371) 17)
  ; 912,1557 -> 963,1670
  (road city-loc-372 city-loc-25)
  (= (road-length city-loc-372 city-loc-25) 13)
  ; 963,1670 -> 912,1557
  (road city-loc-25 city-loc-372)
  (= (road-length city-loc-25 city-loc-372) 13)
  ; 912,1557 -> 920,1424
  (road city-loc-372 city-loc-134)
  (= (road-length city-loc-372 city-loc-134) 14)
  ; 920,1424 -> 912,1557
  (road city-loc-134 city-loc-372)
  (= (road-length city-loc-134 city-loc-372) 14)
  ; 2594,1517 -> 2770,1489
  (road city-loc-373 city-loc-166)
  (= (road-length city-loc-373 city-loc-166) 18)
  ; 2770,1489 -> 2594,1517
  (road city-loc-166 city-loc-373)
  (= (road-length city-loc-166 city-loc-373) 18)
  ; 2594,1517 -> 2457,1577
  (road city-loc-373 city-loc-201)
  (= (road-length city-loc-373 city-loc-201) 15)
  ; 2457,1577 -> 2594,1517
  (road city-loc-201 city-loc-373)
  (= (road-length city-loc-201 city-loc-373) 15)
  ; 2594,1517 -> 2518,1406
  (road city-loc-373 city-loc-332)
  (= (road-length city-loc-373 city-loc-332) 14)
  ; 2518,1406 -> 2594,1517
  (road city-loc-332 city-loc-373)
  (= (road-length city-loc-332 city-loc-373) 14)
  ; 2594,1517 -> 2669,1682
  (road city-loc-373 city-loc-352)
  (= (road-length city-loc-373 city-loc-352) 19)
  ; 2669,1682 -> 2594,1517
  (road city-loc-352 city-loc-373)
  (= (road-length city-loc-352 city-loc-373) 19)
  ; 3356,2185 -> 3239,2200
  (road city-loc-374 city-loc-44)
  (= (road-length city-loc-374 city-loc-44) 12)
  ; 3239,2200 -> 3356,2185
  (road city-loc-44 city-loc-374)
  (= (road-length city-loc-44 city-loc-374) 12)
  ; 3356,2185 -> 3333,2060
  (road city-loc-374 city-loc-100)
  (= (road-length city-loc-374 city-loc-100) 13)
  ; 3333,2060 -> 3356,2185
  (road city-loc-100 city-loc-374)
  (= (road-length city-loc-100 city-loc-374) 13)
  ; 2201,881 -> 2228,992
  (road city-loc-375 city-loc-63)
  (= (road-length city-loc-375 city-loc-63) 12)
  ; 2228,992 -> 2201,881
  (road city-loc-63 city-loc-375)
  (= (road-length city-loc-63 city-loc-375) 12)
  ; 2201,881 -> 2362,823
  (road city-loc-375 city-loc-177)
  (= (road-length city-loc-375 city-loc-177) 18)
  ; 2362,823 -> 2201,881
  (road city-loc-177 city-loc-375)
  (= (road-length city-loc-177 city-loc-375) 18)
  ; 2201,881 -> 2093,1014
  (road city-loc-375 city-loc-255)
  (= (road-length city-loc-375 city-loc-255) 18)
  ; 2093,1014 -> 2201,881
  (road city-loc-255 city-loc-375)
  (= (road-length city-loc-255 city-loc-375) 18)
  ; 532,563 -> 616,721
  (road city-loc-376 city-loc-105)
  (= (road-length city-loc-376 city-loc-105) 18)
  ; 616,721 -> 532,563
  (road city-loc-105 city-loc-376)
  (= (road-length city-loc-105 city-loc-376) 18)
  ; 532,563 -> 415,511
  (road city-loc-376 city-loc-333)
  (= (road-length city-loc-376 city-loc-333) 13)
  ; 415,511 -> 532,563
  (road city-loc-333 city-loc-376)
  (= (road-length city-loc-333 city-loc-376) 13)
  ; 2413,3267 -> 2315,3358
  (road city-loc-377 city-loc-150)
  (= (road-length city-loc-377 city-loc-150) 14)
  ; 2315,3358 -> 2413,3267
  (road city-loc-150 city-loc-377)
  (= (road-length city-loc-150 city-loc-377) 14)
  ; 2413,3267 -> 2404,3163
  (road city-loc-377 city-loc-168)
  (= (road-length city-loc-377 city-loc-168) 11)
  ; 2404,3163 -> 2413,3267
  (road city-loc-168 city-loc-377)
  (= (road-length city-loc-168 city-loc-377) 11)
  ; 2413,3267 -> 2521,3326
  (road city-loc-377 city-loc-202)
  (= (road-length city-loc-377 city-loc-202) 13)
  ; 2521,3326 -> 2413,3267
  (road city-loc-202 city-loc-377)
  (= (road-length city-loc-202 city-loc-377) 13)
  ; 2289,2660 -> 2420,2517
  (road city-loc-378 city-loc-8)
  (= (road-length city-loc-378 city-loc-8) 20)
  ; 2420,2517 -> 2289,2660
  (road city-loc-8 city-loc-378)
  (= (road-length city-loc-8 city-loc-378) 20)
  ; 2289,2660 -> 2374,2831
  (road city-loc-378 city-loc-123)
  (= (road-length city-loc-378 city-loc-123) 20)
  ; 2374,2831 -> 2289,2660
  (road city-loc-123 city-loc-378)
  (= (road-length city-loc-123 city-loc-378) 20)
  ; 2289,2660 -> 2276,2780
  (road city-loc-378 city-loc-167)
  (= (road-length city-loc-378 city-loc-167) 13)
  ; 2276,2780 -> 2289,2660
  (road city-loc-167 city-loc-378)
  (= (road-length city-loc-167 city-loc-378) 13)
  ; 2289,2660 -> 2188,2677
  (road city-loc-378 city-loc-244)
  (= (road-length city-loc-378 city-loc-244) 11)
  ; 2188,2677 -> 2289,2660
  (road city-loc-244 city-loc-378)
  (= (road-length city-loc-244 city-loc-378) 11)
  ; 2289,2660 -> 2117,2589
  (road city-loc-378 city-loc-349)
  (= (road-length city-loc-378 city-loc-349) 19)
  ; 2117,2589 -> 2289,2660
  (road city-loc-349 city-loc-378)
  (= (road-length city-loc-349 city-loc-378) 19)
  ; 2289,2660 -> 2456,2637
  (road city-loc-378 city-loc-362)
  (= (road-length city-loc-378 city-loc-362) 17)
  ; 2456,2637 -> 2289,2660
  (road city-loc-362 city-loc-378)
  (= (road-length city-loc-362 city-loc-378) 17)
  ; 2289,2660 -> 2241,2561
  (road city-loc-378 city-loc-367)
  (= (road-length city-loc-378 city-loc-367) 11)
  ; 2241,2561 -> 2289,2660
  (road city-loc-367 city-loc-378)
  (= (road-length city-loc-367 city-loc-378) 11)
  ; 780,845 -> 885,903
  (road city-loc-379 city-loc-152)
  (= (road-length city-loc-379 city-loc-152) 12)
  ; 885,903 -> 780,845
  (road city-loc-152 city-loc-379)
  (= (road-length city-loc-152 city-loc-379) 12)
  ; 1696,791 -> 1601,625
  (road city-loc-380 city-loc-49)
  (= (road-length city-loc-380 city-loc-49) 20)
  ; 1601,625 -> 1696,791
  (road city-loc-49 city-loc-380)
  (= (road-length city-loc-49 city-loc-380) 20)
  ; 1696,791 -> 1636,910
  (road city-loc-380 city-loc-210)
  (= (road-length city-loc-380 city-loc-210) 14)
  ; 1636,910 -> 1696,791
  (road city-loc-210 city-loc-380)
  (= (road-length city-loc-210 city-loc-380) 14)
  ; 1696,791 -> 1594,773
  (road city-loc-380 city-loc-262)
  (= (road-length city-loc-380 city-loc-262) 11)
  ; 1594,773 -> 1696,791
  (road city-loc-262 city-loc-380)
  (= (road-length city-loc-262 city-loc-380) 11)
  ; 1696,791 -> 1773,675
  (road city-loc-380 city-loc-302)
  (= (road-length city-loc-380 city-loc-302) 14)
  ; 1773,675 -> 1696,791
  (road city-loc-302 city-loc-380)
  (= (road-length city-loc-302 city-loc-380) 14)
  ; 1325,2356 -> 1385,2484
  (road city-loc-381 city-loc-121)
  (= (road-length city-loc-381 city-loc-121) 15)
  ; 1385,2484 -> 1325,2356
  (road city-loc-121 city-loc-381)
  (= (road-length city-loc-121 city-loc-381) 15)
  ; 1325,2356 -> 1218,2263
  (road city-loc-381 city-loc-199)
  (= (road-length city-loc-381 city-loc-199) 15)
  ; 1218,2263 -> 1325,2356
  (road city-loc-199 city-loc-381)
  (= (road-length city-loc-199 city-loc-381) 15)
  ; 1325,2356 -> 1313,2220
  (road city-loc-381 city-loc-312)
  (= (road-length city-loc-381 city-loc-312) 14)
  ; 1313,2220 -> 1325,2356
  (road city-loc-312 city-loc-381)
  (= (road-length city-loc-312 city-loc-381) 14)
  ; 1809,2741 -> 1991,2741
  (road city-loc-382 city-loc-50)
  (= (road-length city-loc-382 city-loc-50) 19)
  ; 1991,2741 -> 1809,2741
  (road city-loc-50 city-loc-382)
  (= (road-length city-loc-50 city-loc-382) 19)
  ; 1809,2741 -> 1762,2915
  (road city-loc-382 city-loc-69)
  (= (road-length city-loc-382 city-loc-69) 18)
  ; 1762,2915 -> 1809,2741
  (road city-loc-69 city-loc-382)
  (= (road-length city-loc-69 city-loc-382) 18)
  ; 1809,2741 -> 1891,2848
  (road city-loc-382 city-loc-113)
  (= (road-length city-loc-382 city-loc-113) 14)
  ; 1891,2848 -> 1809,2741
  (road city-loc-113 city-loc-382)
  (= (road-length city-loc-113 city-loc-382) 14)
  ; 1809,2741 -> 1696,2753
  (road city-loc-382 city-loc-245)
  (= (road-length city-loc-382 city-loc-245) 12)
  ; 1696,2753 -> 1809,2741
  (road city-loc-245 city-loc-382)
  (= (road-length city-loc-245 city-loc-382) 12)
  ; 23,381 -> 118,235
  (road city-loc-383 city-loc-353)
  (= (road-length city-loc-383 city-loc-353) 18)
  ; 118,235 -> 23,381
  (road city-loc-353 city-loc-383)
  (= (road-length city-loc-353 city-loc-383) 18)
  ; 3340,682 -> 3273,837
  (road city-loc-384 city-loc-99)
  (= (road-length city-loc-384 city-loc-99) 17)
  ; 3273,837 -> 3340,682
  (road city-loc-99 city-loc-384)
  (= (road-length city-loc-99 city-loc-384) 17)
  ; 1768,1548 -> 1790,1440
  (road city-loc-385 city-loc-77)
  (= (road-length city-loc-385 city-loc-77) 11)
  ; 1790,1440 -> 1768,1548
  (road city-loc-77 city-loc-385)
  (= (road-length city-loc-77 city-loc-385) 11)
  ; 1768,1548 -> 1894,1483
  (road city-loc-385 city-loc-354)
  (= (road-length city-loc-385 city-loc-354) 15)
  ; 1894,1483 -> 1768,1548
  (road city-loc-354 city-loc-385)
  (= (road-length city-loc-354 city-loc-385) 15)
  ; 1768,1548 -> 1772,1656
  (road city-loc-385 city-loc-356)
  (= (road-length city-loc-385 city-loc-356) 11)
  ; 1772,1656 -> 1768,1548
  (road city-loc-356 city-loc-385)
  (= (road-length city-loc-356 city-loc-385) 11)
  ; 1747,2517 -> 1936,2538
  (road city-loc-386 city-loc-24)
  (= (road-length city-loc-386 city-loc-24) 19)
  ; 1936,2538 -> 1747,2517
  (road city-loc-24 city-loc-386)
  (= (road-length city-loc-24 city-loc-386) 19)
  ; 1747,2517 -> 1625,2669
  (road city-loc-386 city-loc-52)
  (= (road-length city-loc-386 city-loc-52) 20)
  ; 1625,2669 -> 1747,2517
  (road city-loc-52 city-loc-386)
  (= (road-length city-loc-52 city-loc-386) 20)
  ; 1747,2517 -> 1744,2330
  (road city-loc-386 city-loc-162)
  (= (road-length city-loc-386 city-loc-162) 19)
  ; 1744,2330 -> 1747,2517
  (road city-loc-162 city-loc-386)
  (= (road-length city-loc-162 city-loc-386) 19)
  ; 1747,2517 -> 1608,2477
  (road city-loc-386 city-loc-169)
  (= (road-length city-loc-386 city-loc-169) 15)
  ; 1608,2477 -> 1747,2517
  (road city-loc-169 city-loc-386)
  (= (road-length city-loc-169 city-loc-386) 15)
  ; 1747,2517 -> 1904,2401
  (road city-loc-386 city-loc-183)
  (= (road-length city-loc-386 city-loc-183) 20)
  ; 1904,2401 -> 1747,2517
  (road city-loc-183 city-loc-386)
  (= (road-length city-loc-183 city-loc-386) 20)
  ; 353,3187 -> 453,3116
  (road city-loc-387 city-loc-17)
  (= (road-length city-loc-387 city-loc-17) 13)
  ; 453,3116 -> 353,3187
  (road city-loc-17 city-loc-387)
  (= (road-length city-loc-17 city-loc-387) 13)
  ; 353,3187 -> 414,3352
  (road city-loc-387 city-loc-326)
  (= (road-length city-loc-387 city-loc-326) 18)
  ; 414,3352 -> 353,3187
  (road city-loc-326 city-loc-387)
  (= (road-length city-loc-326 city-loc-387) 18)
  ; 353,3187 -> 318,3315
  (road city-loc-387 city-loc-361)
  (= (road-length city-loc-387 city-loc-361) 14)
  ; 318,3315 -> 353,3187
  (road city-loc-361 city-loc-387)
  (= (road-length city-loc-361 city-loc-387) 14)
  ; 346,964 -> 229,866
  (road city-loc-388 city-loc-66)
  (= (road-length city-loc-388 city-loc-66) 16)
  ; 229,866 -> 346,964
  (road city-loc-66 city-loc-388)
  (= (road-length city-loc-66 city-loc-388) 16)
  ; 346,964 -> 305,797
  (road city-loc-388 city-loc-138)
  (= (road-length city-loc-388 city-loc-138) 18)
  ; 305,797 -> 346,964
  (road city-loc-138 city-loc-388)
  (= (road-length city-loc-138 city-loc-388) 18)
  ; 346,964 -> 513,886
  (road city-loc-388 city-loc-178)
  (= (road-length city-loc-388 city-loc-178) 19)
  ; 513,886 -> 346,964
  (road city-loc-178 city-loc-388)
  (= (road-length city-loc-178 city-loc-388) 19)
  ; 987,259 -> 1150,180
  (road city-loc-389 city-loc-120)
  (= (road-length city-loc-389 city-loc-120) 19)
  ; 1150,180 -> 987,259
  (road city-loc-120 city-loc-389)
  (= (road-length city-loc-120 city-loc-389) 19)
  ; 987,259 -> 1032,146
  (road city-loc-389 city-loc-233)
  (= (road-length city-loc-389 city-loc-233) 13)
  ; 1032,146 -> 987,259
  (road city-loc-233 city-loc-389)
  (= (road-length city-loc-233 city-loc-389) 13)
  ; 987,259 -> 842,129
  (road city-loc-389 city-loc-288)
  (= (road-length city-loc-389 city-loc-288) 20)
  ; 842,129 -> 987,259
  (road city-loc-288 city-loc-389)
  (= (road-length city-loc-288 city-loc-389) 20)
  ; 987,259 -> 997,375
  (road city-loc-389 city-loc-330)
  (= (road-length city-loc-389 city-loc-330) 12)
  ; 997,375 -> 987,259
  (road city-loc-330 city-loc-389)
  (= (road-length city-loc-330 city-loc-389) 12)
  ; 2779,1325 -> 2877,1204
  (road city-loc-390 city-loc-97)
  (= (road-length city-loc-390 city-loc-97) 16)
  ; 2877,1204 -> 2779,1325
  (road city-loc-97 city-loc-390)
  (= (road-length city-loc-97 city-loc-390) 16)
  ; 2779,1325 -> 2908,1334
  (road city-loc-390 city-loc-149)
  (= (road-length city-loc-390 city-loc-149) 13)
  ; 2908,1334 -> 2779,1325
  (road city-loc-149 city-loc-390)
  (= (road-length city-loc-149 city-loc-390) 13)
  ; 2779,1325 -> 2770,1489
  (road city-loc-390 city-loc-166)
  (= (road-length city-loc-390 city-loc-166) 17)
  ; 2770,1489 -> 2779,1325
  (road city-loc-166 city-loc-390)
  (= (road-length city-loc-166 city-loc-390) 17)
  ; 2779,1325 -> 2756,1173
  (road city-loc-390 city-loc-263)
  (= (road-length city-loc-390 city-loc-263) 16)
  ; 2756,1173 -> 2779,1325
  (road city-loc-263 city-loc-390)
  (= (road-length city-loc-263 city-loc-390) 16)
  ; 689,510 -> 791,471
  (road city-loc-391 city-loc-174)
  (= (road-length city-loc-391 city-loc-174) 11)
  ; 791,471 -> 689,510
  (road city-loc-174 city-loc-391)
  (= (road-length city-loc-174 city-loc-391) 11)
  ; 689,510 -> 532,563
  (road city-loc-391 city-loc-376)
  (= (road-length city-loc-391 city-loc-376) 17)
  ; 532,563 -> 689,510
  (road city-loc-376 city-loc-391)
  (= (road-length city-loc-376 city-loc-391) 17)
  ; 3182,3331 -> 3290,3336
  (road city-loc-392 city-loc-153)
  (= (road-length city-loc-392 city-loc-153) 11)
  ; 3290,3336 -> 3182,3331
  (road city-loc-153 city-loc-392)
  (= (road-length city-loc-153 city-loc-392) 11)
  ; 3182,3331 -> 3015,3323
  (road city-loc-392 city-loc-222)
  (= (road-length city-loc-392 city-loc-222) 17)
  ; 3015,3323 -> 3182,3331
  (road city-loc-222 city-loc-392)
  (= (road-length city-loc-222 city-loc-392) 17)
  ; 3182,3331 -> 3055,3225
  (road city-loc-392 city-loc-292)
  (= (road-length city-loc-392 city-loc-292) 17)
  ; 3055,3225 -> 3182,3331
  (road city-loc-292 city-loc-392)
  (= (road-length city-loc-292 city-loc-392) 17)
  ; 3182,3331 -> 3224,3217
  (road city-loc-392 city-loc-341)
  (= (road-length city-loc-392 city-loc-341) 13)
  ; 3224,3217 -> 3182,3331
  (road city-loc-341 city-loc-392)
  (= (road-length city-loc-341 city-loc-392) 13)
  ; 1598,1062 -> 1570,1254
  (road city-loc-393 city-loc-54)
  (= (road-length city-loc-393 city-loc-54) 20)
  ; 1570,1254 -> 1598,1062
  (road city-loc-54 city-loc-393)
  (= (road-length city-loc-54 city-loc-393) 20)
  ; 1598,1062 -> 1466,1022
  (road city-loc-393 city-loc-110)
  (= (road-length city-loc-393 city-loc-110) 14)
  ; 1466,1022 -> 1598,1062
  (road city-loc-110 city-loc-393)
  (= (road-length city-loc-110 city-loc-393) 14)
  ; 1598,1062 -> 1636,910
  (road city-loc-393 city-loc-210)
  (= (road-length city-loc-393 city-loc-210) 16)
  ; 1636,910 -> 1598,1062
  (road city-loc-210 city-loc-393)
  (= (road-length city-loc-210 city-loc-393) 16)
  ; 1598,1062 -> 1642,1157
  (road city-loc-393 city-loc-243)
  (= (road-length city-loc-393 city-loc-243) 11)
  ; 1642,1157 -> 1598,1062
  (road city-loc-243 city-loc-393)
  (= (road-length city-loc-243 city-loc-393) 11)
  ; 149,500 -> 234,410
  (road city-loc-394 city-loc-102)
  (= (road-length city-loc-394 city-loc-102) 13)
  ; 234,410 -> 149,500
  (road city-loc-102 city-loc-394)
  (= (road-length city-loc-102 city-loc-394) 13)
  ; 149,500 -> 252,629
  (road city-loc-394 city-loc-143)
  (= (road-length city-loc-394 city-loc-143) 17)
  ; 252,629 -> 149,500
  (road city-loc-143 city-loc-394)
  (= (road-length city-loc-143 city-loc-394) 17)
  ; 149,500 -> 79,592
  (road city-loc-394 city-loc-265)
  (= (road-length city-loc-394 city-loc-265) 12)
  ; 79,592 -> 149,500
  (road city-loc-265 city-loc-394)
  (= (road-length city-loc-265 city-loc-394) 12)
  ; 149,500 -> 23,381
  (road city-loc-394 city-loc-383)
  (= (road-length city-loc-394 city-loc-383) 18)
  ; 23,381 -> 149,500
  (road city-loc-383 city-loc-394)
  (= (road-length city-loc-383 city-loc-394) 18)
  ; 1345,2698 -> 1522,2646
  (road city-loc-395 city-loc-7)
  (= (road-length city-loc-395 city-loc-7) 19)
  ; 1522,2646 -> 1345,2698
  (road city-loc-7 city-loc-395)
  (= (road-length city-loc-7 city-loc-395) 19)
  ; 1345,2698 -> 1250,2760
  (road city-loc-395 city-loc-46)
  (= (road-length city-loc-395 city-loc-46) 12)
  ; 1250,2760 -> 1345,2698
  (road city-loc-46 city-loc-395)
  (= (road-length city-loc-46 city-loc-395) 12)
  ; 1345,2698 -> 1281,2602
  (road city-loc-395 city-loc-158)
  (= (road-length city-loc-395 city-loc-158) 12)
  ; 1281,2602 -> 1345,2698
  (road city-loc-158 city-loc-395)
  (= (road-length city-loc-158 city-loc-395) 12)
  ; 1345,2698 -> 1524,2759
  (road city-loc-395 city-loc-281)
  (= (road-length city-loc-395 city-loc-281) 19)
  ; 1524,2759 -> 1345,2698
  (road city-loc-281 city-loc-395)
  (= (road-length city-loc-281 city-loc-395) 19)
  ; 3198,711 -> 3160,582
  (road city-loc-396 city-loc-37)
  (= (road-length city-loc-396 city-loc-37) 14)
  ; 3160,582 -> 3198,711
  (road city-loc-37 city-loc-396)
  (= (road-length city-loc-37 city-loc-396) 14)
  ; 3198,711 -> 3273,837
  (road city-loc-396 city-loc-99)
  (= (road-length city-loc-396 city-loc-99) 15)
  ; 3273,837 -> 3198,711
  (road city-loc-99 city-loc-396)
  (= (road-length city-loc-99 city-loc-396) 15)
  ; 3198,711 -> 3340,682
  (road city-loc-396 city-loc-384)
  (= (road-length city-loc-396 city-loc-384) 15)
  ; 3340,682 -> 3198,711
  (road city-loc-384 city-loc-396)
  (= (road-length city-loc-384 city-loc-396) 15)
  ; 2411,21 -> 2285,88
  (road city-loc-397 city-loc-9)
  (= (road-length city-loc-397 city-loc-9) 15)
  ; 2285,88 -> 2411,21
  (road city-loc-9 city-loc-397)
  (= (road-length city-loc-9 city-loc-397) 15)
  ; 2004,1550 -> 1973,1660
  (road city-loc-398 city-loc-1)
  (= (road-length city-loc-398 city-loc-1) 12)
  ; 1973,1660 -> 2004,1550
  (road city-loc-1 city-loc-398)
  (= (road-length city-loc-1 city-loc-398) 12)
  ; 2004,1550 -> 1996,1444
  (road city-loc-398 city-loc-159)
  (= (road-length city-loc-398 city-loc-159) 11)
  ; 1996,1444 -> 2004,1550
  (road city-loc-159 city-loc-398)
  (= (road-length city-loc-159 city-loc-398) 11)
  ; 2004,1550 -> 2095,1634
  (road city-loc-398 city-loc-346)
  (= (road-length city-loc-398 city-loc-346) 13)
  ; 2095,1634 -> 2004,1550
  (road city-loc-346 city-loc-398)
  (= (road-length city-loc-346 city-loc-398) 13)
  ; 2004,1550 -> 1894,1483
  (road city-loc-398 city-loc-354)
  (= (road-length city-loc-398 city-loc-354) 13)
  ; 1894,1483 -> 2004,1550
  (road city-loc-354 city-loc-398)
  (= (road-length city-loc-354 city-loc-398) 13)
  ; 1228,3347 -> 1330,3374
  (road city-loc-399 city-loc-191)
  (= (road-length city-loc-399 city-loc-191) 11)
  ; 1330,3374 -> 1228,3347
  (road city-loc-191 city-loc-399)
  (= (road-length city-loc-191 city-loc-399) 11)
  ; 1065,787 -> 1137,907
  (road city-loc-400 city-loc-76)
  (= (road-length city-loc-400 city-loc-76) 14)
  ; 1137,907 -> 1065,787
  (road city-loc-76 city-loc-400)
  (= (road-length city-loc-76 city-loc-400) 14)
  ; 1065,787 -> 1068,613
  (road city-loc-400 city-loc-236)
  (= (road-length city-loc-400 city-loc-236) 18)
  ; 1068,613 -> 1065,787
  (road city-loc-236 city-loc-400)
  (= (road-length city-loc-236 city-loc-400) 18)
  ; 1065,787 -> 1157,722
  (road city-loc-400 city-loc-239)
  (= (road-length city-loc-400 city-loc-239) 12)
  ; 1157,722 -> 1065,787
  (road city-loc-239 city-loc-400)
  (= (road-length city-loc-239 city-loc-400) 12)
  ; 1877,3373 -> 1952,3287
  (road city-loc-401 city-loc-22)
  (= (road-length city-loc-401 city-loc-22) 12)
  ; 1952,3287 -> 1877,3373
  (road city-loc-22 city-loc-401)
  (= (road-length city-loc-22 city-loc-401) 12)
  ; 1877,3373 -> 1728,3317
  (road city-loc-401 city-loc-358)
  (= (road-length city-loc-401 city-loc-358) 16)
  ; 1728,3317 -> 1877,3373
  (road city-loc-358 city-loc-401)
  (= (road-length city-loc-358 city-loc-401) 16)
  ; 3001,1250 -> 2984,1418
  (road city-loc-402 city-loc-42)
  (= (road-length city-loc-402 city-loc-42) 17)
  ; 2984,1418 -> 3001,1250
  (road city-loc-42 city-loc-402)
  (= (road-length city-loc-42 city-loc-402) 17)
  ; 3001,1250 -> 2877,1204
  (road city-loc-402 city-loc-97)
  (= (road-length city-loc-402 city-loc-97) 14)
  ; 2877,1204 -> 3001,1250
  (road city-loc-97 city-loc-402)
  (= (road-length city-loc-97 city-loc-402) 14)
  ; 3001,1250 -> 2908,1334
  (road city-loc-402 city-loc-149)
  (= (road-length city-loc-402 city-loc-149) 13)
  ; 2908,1334 -> 3001,1250
  (road city-loc-149 city-loc-402)
  (= (road-length city-loc-149 city-loc-402) 13)
  ; 3001,1250 -> 3092,1192
  (road city-loc-402 city-loc-216)
  (= (road-length city-loc-402 city-loc-216) 11)
  ; 3092,1192 -> 3001,1250
  (road city-loc-216 city-loc-402)
  (= (road-length city-loc-216 city-loc-402) 11)
  ; 242,3111 -> 182,3007
  (road city-loc-403 city-loc-204)
  (= (road-length city-loc-403 city-loc-204) 12)
  ; 182,3007 -> 242,3111
  (road city-loc-204 city-loc-403)
  (= (road-length city-loc-204 city-loc-403) 12)
  ; 242,3111 -> 353,3187
  (road city-loc-403 city-loc-387)
  (= (road-length city-loc-403 city-loc-387) 14)
  ; 353,3187 -> 242,3111
  (road city-loc-387 city-loc-403)
  (= (road-length city-loc-387 city-loc-403) 14)
  ; 3028,1662 -> 2865,1712
  (road city-loc-404 city-loc-47)
  (= (road-length city-loc-404 city-loc-47) 17)
  ; 2865,1712 -> 3028,1662
  (road city-loc-47 city-loc-404)
  (= (road-length city-loc-47 city-loc-404) 17)
  ; 3028,1662 -> 3082,1518
  (road city-loc-404 city-loc-160)
  (= (road-length city-loc-404 city-loc-160) 16)
  ; 3082,1518 -> 3028,1662
  (road city-loc-160 city-loc-404)
  (= (road-length city-loc-160 city-loc-404) 16)
  ; 3028,1662 -> 3075,1797
  (road city-loc-404 city-loc-351)
  (= (road-length city-loc-404 city-loc-351) 15)
  ; 3075,1797 -> 3028,1662
  (road city-loc-351 city-loc-404)
  (= (road-length city-loc-351 city-loc-404) 15)
  ; 2606,1089 -> 2582,1277
  (road city-loc-405 city-loc-57)
  (= (road-length city-loc-405 city-loc-57) 19)
  ; 2582,1277 -> 2606,1089
  (road city-loc-57 city-loc-405)
  (= (road-length city-loc-57 city-loc-405) 19)
  ; 2606,1089 -> 2634,901
  (road city-loc-405 city-loc-215)
  (= (road-length city-loc-405 city-loc-215) 19)
  ; 2634,901 -> 2606,1089
  (road city-loc-215 city-loc-405)
  (= (road-length city-loc-215 city-loc-405) 19)
  ; 2606,1089 -> 2718,1036
  (road city-loc-405 city-loc-229)
  (= (road-length city-loc-405 city-loc-229) 13)
  ; 2718,1036 -> 2606,1089
  (road city-loc-229 city-loc-405)
  (= (road-length city-loc-229 city-loc-405) 13)
  ; 2606,1089 -> 2756,1173
  (road city-loc-405 city-loc-263)
  (= (road-length city-loc-405 city-loc-263) 18)
  ; 2756,1173 -> 2606,1089
  (road city-loc-263 city-loc-405)
  (= (road-length city-loc-263 city-loc-405) 18)
  ; 2606,1089 -> 2433,999
  (road city-loc-405 city-loc-347)
  (= (road-length city-loc-405 city-loc-347) 20)
  ; 2433,999 -> 2606,1089
  (road city-loc-347 city-loc-405)
  (= (road-length city-loc-347 city-loc-405) 20)
  ; 2542,1679 -> 2474,1791
  (road city-loc-406 city-loc-171)
  (= (road-length city-loc-406 city-loc-171) 14)
  ; 2474,1791 -> 2542,1679
  (road city-loc-171 city-loc-406)
  (= (road-length city-loc-171 city-loc-406) 14)
  ; 2542,1679 -> 2457,1577
  (road city-loc-406 city-loc-201)
  (= (road-length city-loc-406 city-loc-201) 14)
  ; 2457,1577 -> 2542,1679
  (road city-loc-201 city-loc-406)
  (= (road-length city-loc-201 city-loc-406) 14)
  ; 2542,1679 -> 2606,1828
  (road city-loc-406 city-loc-286)
  (= (road-length city-loc-406 city-loc-286) 17)
  ; 2606,1828 -> 2542,1679
  (road city-loc-286 city-loc-406)
  (= (road-length city-loc-286 city-loc-406) 17)
  ; 2542,1679 -> 2669,1682
  (road city-loc-406 city-loc-352)
  (= (road-length city-loc-406 city-loc-352) 13)
  ; 2669,1682 -> 2542,1679
  (road city-loc-352 city-loc-406)
  (= (road-length city-loc-352 city-loc-406) 13)
  ; 2542,1679 -> 2594,1517
  (road city-loc-406 city-loc-373)
  (= (road-length city-loc-406 city-loc-373) 17)
  ; 2594,1517 -> 2542,1679
  (road city-loc-373 city-loc-406)
  (= (road-length city-loc-373 city-loc-406) 17)
  ; 359,2117 -> 547,2127
  (road city-loc-407 city-loc-208)
  (= (road-length city-loc-407 city-loc-208) 19)
  ; 547,2127 -> 359,2117
  (road city-loc-208 city-loc-407)
  (= (road-length city-loc-208 city-loc-407) 19)
  ; 359,2117 -> 447,2238
  (road city-loc-407 city-loc-269)
  (= (road-length city-loc-407 city-loc-269) 15)
  ; 447,2238 -> 359,2117
  (road city-loc-269 city-loc-407)
  (= (road-length city-loc-269 city-loc-407) 15)
  ; 359,2117 -> 396,2021
  (road city-loc-407 city-loc-304)
  (= (road-length city-loc-407 city-loc-304) 11)
  ; 396,2021 -> 359,2117
  (road city-loc-304 city-loc-407)
  (= (road-length city-loc-304 city-loc-407) 11)
  ; 359,2117 -> 243,2184
  (road city-loc-407 city-loc-360)
  (= (road-length city-loc-407 city-loc-360) 14)
  ; 243,2184 -> 359,2117
  (road city-loc-360 city-loc-407)
  (= (road-length city-loc-360 city-loc-407) 14)
  ; 331,1262 -> 479,1160
  (road city-loc-408 city-loc-173)
  (= (road-length city-loc-408 city-loc-173) 18)
  ; 479,1160 -> 331,1262
  (road city-loc-173 city-loc-408)
  (= (road-length city-loc-173 city-loc-408) 18)
  ; 331,1262 -> 459,1375
  (road city-loc-408 city-loc-320)
  (= (road-length city-loc-408 city-loc-320) 18)
  ; 459,1375 -> 331,1262
  (road city-loc-320 city-loc-408)
  (= (road-length city-loc-320 city-loc-408) 18)
  ; 105,3133 -> 182,3007
  (road city-loc-409 city-loc-204)
  (= (road-length city-loc-409 city-loc-204) 15)
  ; 182,3007 -> 105,3133
  (road city-loc-204 city-loc-409)
  (= (road-length city-loc-204 city-loc-409) 15)
  ; 105,3133 -> 34,3298
  (road city-loc-409 city-loc-224)
  (= (road-length city-loc-409 city-loc-224) 18)
  ; 34,3298 -> 105,3133
  (road city-loc-224 city-loc-409)
  (= (road-length city-loc-224 city-loc-409) 18)
  ; 105,3133 -> 242,3111
  (road city-loc-409 city-loc-403)
  (= (road-length city-loc-409 city-loc-403) 14)
  ; 242,3111 -> 105,3133
  (road city-loc-403 city-loc-409)
  (= (road-length city-loc-403 city-loc-409) 14)
  ; 1277,3069 -> 1188,3117
  (road city-loc-410 city-loc-126)
  (= (road-length city-loc-410 city-loc-126) 11)
  ; 1188,3117 -> 1277,3069
  (road city-loc-126 city-loc-410)
  (= (road-length city-loc-126 city-loc-410) 11)
  ; 1277,3069 -> 1394,2917
  (road city-loc-410 city-loc-189)
  (= (road-length city-loc-410 city-loc-189) 20)
  ; 1394,2917 -> 1277,3069
  (road city-loc-189 city-loc-410)
  (= (road-length city-loc-189 city-loc-410) 20)
  ; 1277,3069 -> 1239,2949
  (road city-loc-410 city-loc-278)
  (= (road-length city-loc-410 city-loc-278) 13)
  ; 1239,2949 -> 1277,3069
  (road city-loc-278 city-loc-410)
  (= (road-length city-loc-278 city-loc-410) 13)
  ; 1359,3218 -> 1513,3306
  (road city-loc-411 city-loc-188)
  (= (road-length city-loc-411 city-loc-188) 18)
  ; 1513,3306 -> 1359,3218
  (road city-loc-188 city-loc-411)
  (= (road-length city-loc-188 city-loc-411) 18)
  ; 1359,3218 -> 1330,3374
  (road city-loc-411 city-loc-191)
  (= (road-length city-loc-411 city-loc-191) 16)
  ; 1330,3374 -> 1359,3218
  (road city-loc-191 city-loc-411)
  (= (road-length city-loc-191 city-loc-411) 16)
  ; 1359,3218 -> 1228,3347
  (road city-loc-411 city-loc-399)
  (= (road-length city-loc-411 city-loc-399) 19)
  ; 1228,3347 -> 1359,3218
  (road city-loc-399 city-loc-411)
  (= (road-length city-loc-399 city-loc-411) 19)
  ; 1359,3218 -> 1277,3069
  (road city-loc-411 city-loc-410)
  (= (road-length city-loc-411 city-loc-410) 17)
  ; 1277,3069 -> 1359,3218
  (road city-loc-410 city-loc-411)
  (= (road-length city-loc-410 city-loc-411) 17)
  ; 2209,767 -> 2304,708
  (road city-loc-412 city-loc-132)
  (= (road-length city-loc-412 city-loc-132) 12)
  ; 2304,708 -> 2209,767
  (road city-loc-132 city-loc-412)
  (= (road-length city-loc-132 city-loc-412) 12)
  ; 2209,767 -> 2188,656
  (road city-loc-412 city-loc-145)
  (= (road-length city-loc-412 city-loc-145) 12)
  ; 2188,656 -> 2209,767
  (road city-loc-145 city-loc-412)
  (= (road-length city-loc-145 city-loc-412) 12)
  ; 2209,767 -> 2362,823
  (road city-loc-412 city-loc-177)
  (= (road-length city-loc-412 city-loc-177) 17)
  ; 2362,823 -> 2209,767
  (road city-loc-177 city-loc-412)
  (= (road-length city-loc-177 city-loc-412) 17)
  ; 2209,767 -> 2201,881
  (road city-loc-412 city-loc-375)
  (= (road-length city-loc-412 city-loc-375) 12)
  ; 2201,881 -> 2209,767
  (road city-loc-375 city-loc-412)
  (= (road-length city-loc-375 city-loc-412) 12)
  ; 1424,1535 -> 1378,1401
  (road city-loc-413 city-loc-18)
  (= (road-length city-loc-413 city-loc-18) 15)
  ; 1378,1401 -> 1424,1535
  (road city-loc-18 city-loc-413)
  (= (road-length city-loc-18 city-loc-413) 15)
  ; 1424,1535 -> 1256,1520
  (road city-loc-413 city-loc-48)
  (= (road-length city-loc-413 city-loc-48) 17)
  ; 1256,1520 -> 1424,1535
  (road city-loc-48 city-loc-413)
  (= (road-length city-loc-48 city-loc-413) 17)
  ; 1424,1535 -> 1498,1465
  (road city-loc-413 city-loc-250)
  (= (road-length city-loc-413 city-loc-250) 11)
  ; 1498,1465 -> 1424,1535
  (road city-loc-250 city-loc-413)
  (= (road-length city-loc-250 city-loc-413) 11)
  ; 1424,1535 -> 1270,1641
  (road city-loc-413 city-loc-274)
  (= (road-length city-loc-413 city-loc-274) 19)
  ; 1270,1641 -> 1424,1535
  (road city-loc-274 city-loc-413)
  (= (road-length city-loc-274 city-loc-413) 19)
  ; 599,3361 -> 613,3224
  (road city-loc-414 city-loc-109)
  (= (road-length city-loc-414 city-loc-109) 14)
  ; 613,3224 -> 599,3361
  (road city-loc-109 city-loc-414)
  (= (road-length city-loc-109 city-loc-414) 14)
  ; 599,3361 -> 414,3352
  (road city-loc-414 city-loc-326)
  (= (road-length city-loc-414 city-loc-326) 19)
  ; 414,3352 -> 599,3361
  (road city-loc-326 city-loc-414)
  (= (road-length city-loc-326 city-loc-414) 19)
  ; 599,3361 -> 776,3343
  (road city-loc-414 city-loc-329)
  (= (road-length city-loc-414 city-loc-329) 18)
  ; 776,3343 -> 599,3361
  (road city-loc-329 city-loc-414)
  (= (road-length city-loc-329 city-loc-414) 18)
  ; 3239,2316 -> 3239,2200
  (road city-loc-415 city-loc-44)
  (= (road-length city-loc-415 city-loc-44) 12)
  ; 3239,2200 -> 3239,2316
  (road city-loc-44 city-loc-415)
  (= (road-length city-loc-44 city-loc-415) 12)
  ; 3239,2316 -> 3153,2464
  (road city-loc-415 city-loc-336)
  (= (road-length city-loc-415 city-loc-336) 18)
  ; 3153,2464 -> 3239,2316
  (road city-loc-336 city-loc-415)
  (= (road-length city-loc-336 city-loc-415) 18)
  ; 3239,2316 -> 3356,2185
  (road city-loc-415 city-loc-374)
  (= (road-length city-loc-415 city-loc-374) 18)
  ; 3356,2185 -> 3239,2316
  (road city-loc-374 city-loc-415)
  (= (road-length city-loc-374 city-loc-415) 18)
  ; 1359,1066 -> 1271,978
  (road city-loc-416 city-loc-65)
  (= (road-length city-loc-416 city-loc-65) 13)
  ; 1271,978 -> 1359,1066
  (road city-loc-65 city-loc-416)
  (= (road-length city-loc-65 city-loc-416) 13)
  ; 1359,1066 -> 1466,1022
  (road city-loc-416 city-loc-110)
  (= (road-length city-loc-416 city-loc-110) 12)
  ; 1466,1022 -> 1359,1066
  (road city-loc-110 city-loc-416)
  (= (road-length city-loc-110 city-loc-416) 12)
  ; 1359,1066 -> 1371,874
  (road city-loc-416 city-loc-260)
  (= (road-length city-loc-416 city-loc-260) 20)
  ; 1371,874 -> 1359,1066
  (road city-loc-260 city-loc-416)
  (= (road-length city-loc-260 city-loc-416) 20)
  ; 1359,1066 -> 1310,1178
  (road city-loc-416 city-loc-350)
  (= (road-length city-loc-416 city-loc-350) 13)
  ; 1310,1178 -> 1359,1066
  (road city-loc-350 city-loc-416)
  (= (road-length city-loc-350 city-loc-416) 13)
  ; 2614,2919 -> 2437,2993
  (road city-loc-417 city-loc-39)
  (= (road-length city-loc-417 city-loc-39) 20)
  ; 2437,2993 -> 2614,2919
  (road city-loc-39 city-loc-417)
  (= (road-length city-loc-39 city-loc-417) 20)
  ; 2614,2919 -> 2689,2850
  (road city-loc-417 city-loc-131)
  (= (road-length city-loc-417 city-loc-131) 11)
  ; 2689,2850 -> 2614,2919
  (road city-loc-131 city-loc-417)
  (= (road-length city-loc-131 city-loc-417) 11)
  ; 2614,2919 -> 2516,2869
  (road city-loc-417 city-loc-141)
  (= (road-length city-loc-417 city-loc-141) 11)
  ; 2516,2869 -> 2614,2919
  (road city-loc-141 city-loc-417)
  (= (road-length city-loc-141 city-loc-417) 11)
  ; 2614,2919 -> 2638,2730
  (road city-loc-417 city-loc-170)
  (= (road-length city-loc-417 city-loc-170) 20)
  ; 2638,2730 -> 2614,2919
  (road city-loc-170 city-loc-417)
  (= (road-length city-loc-170 city-loc-417) 20)
  ; 2614,2919 -> 2759,2968
  (road city-loc-417 city-loc-176)
  (= (road-length city-loc-417 city-loc-176) 16)
  ; 2759,2968 -> 2614,2919
  (road city-loc-176 city-loc-417)
  (= (road-length city-loc-176 city-loc-417) 16)
  ; 738,1081 -> 632,1021
  (road city-loc-418 city-loc-283)
  (= (road-length city-loc-418 city-loc-283) 13)
  ; 632,1021 -> 738,1081
  (road city-loc-283 city-loc-418)
  (= (road-length city-loc-283 city-loc-418) 13)
  ; 738,1081 -> 819,1212
  (road city-loc-418 city-loc-314)
  (= (road-length city-loc-418 city-loc-314) 16)
  ; 819,1212 -> 738,1081
  (road city-loc-314 city-loc-418)
  (= (road-length city-loc-314 city-loc-418) 16)
  ; 931,12 -> 1032,146
  (road city-loc-419 city-loc-233)
  (= (road-length city-loc-419 city-loc-233) 17)
  ; 1032,146 -> 931,12
  (road city-loc-233 city-loc-419)
  (= (road-length city-loc-233 city-loc-419) 17)
  ; 931,12 -> 842,129
  (road city-loc-419 city-loc-288)
  (= (road-length city-loc-419 city-loc-288) 15)
  ; 842,129 -> 931,12
  (road city-loc-288 city-loc-419)
  (= (road-length city-loc-288 city-loc-419) 15)
  ; 3260,2458 -> 3153,2464
  (road city-loc-420 city-loc-336)
  (= (road-length city-loc-420 city-loc-336) 11)
  ; 3153,2464 -> 3260,2458
  (road city-loc-336 city-loc-420)
  (= (road-length city-loc-336 city-loc-420) 11)
  ; 3260,2458 -> 3239,2316
  (road city-loc-420 city-loc-415)
  (= (road-length city-loc-420 city-loc-415) 15)
  ; 3239,2316 -> 3260,2458
  (road city-loc-415 city-loc-420)
  (= (road-length city-loc-415 city-loc-420) 15)
  ; 430,1650 -> 403,1525
  (road city-loc-421 city-loc-91)
  (= (road-length city-loc-421 city-loc-91) 13)
  ; 403,1525 -> 430,1650
  (road city-loc-91 city-loc-421)
  (= (road-length city-loc-91 city-loc-421) 13)
  ; 430,1650 -> 368,1728
  (road city-loc-421 city-loc-106)
  (= (road-length city-loc-421 city-loc-106) 10)
  ; 368,1728 -> 430,1650
  (road city-loc-106 city-loc-421)
  (= (road-length city-loc-106 city-loc-421) 10)
  ; 430,1650 -> 542,1557
  (road city-loc-421 city-loc-193)
  (= (road-length city-loc-421 city-loc-193) 15)
  ; 542,1557 -> 430,1650
  (road city-loc-193 city-loc-421)
  (= (road-length city-loc-193 city-loc-421) 15)
  ; 669,885 -> 616,721
  (road city-loc-422 city-loc-105)
  (= (road-length city-loc-422 city-loc-105) 18)
  ; 616,721 -> 669,885
  (road city-loc-105 city-loc-422)
  (= (road-length city-loc-105 city-loc-422) 18)
  ; 669,885 -> 513,886
  (road city-loc-422 city-loc-178)
  (= (road-length city-loc-422 city-loc-178) 16)
  ; 513,886 -> 669,885
  (road city-loc-178 city-loc-422)
  (= (road-length city-loc-178 city-loc-422) 16)
  ; 669,885 -> 632,1021
  (road city-loc-422 city-loc-283)
  (= (road-length city-loc-422 city-loc-283) 15)
  ; 632,1021 -> 669,885
  (road city-loc-283 city-loc-422)
  (= (road-length city-loc-283 city-loc-422) 15)
  ; 669,885 -> 780,845
  (road city-loc-422 city-loc-379)
  (= (road-length city-loc-422 city-loc-379) 12)
  ; 780,845 -> 669,885
  (road city-loc-379 city-loc-422)
  (= (road-length city-loc-379 city-loc-422) 12)
  ; 1474,1311 -> 1378,1401
  (road city-loc-423 city-loc-18)
  (= (road-length city-loc-423 city-loc-18) 14)
  ; 1378,1401 -> 1474,1311
  (road city-loc-18 city-loc-423)
  (= (road-length city-loc-18 city-loc-423) 14)
  ; 1474,1311 -> 1570,1254
  (road city-loc-423 city-loc-54)
  (= (road-length city-loc-423 city-loc-54) 12)
  ; 1570,1254 -> 1474,1311
  (road city-loc-54 city-loc-423)
  (= (road-length city-loc-54 city-loc-423) 12)
  ; 1474,1311 -> 1286,1283
  (road city-loc-423 city-loc-247)
  (= (road-length city-loc-423 city-loc-247) 19)
  ; 1286,1283 -> 1474,1311
  (road city-loc-247 city-loc-423)
  (= (road-length city-loc-247 city-loc-423) 19)
  ; 1474,1311 -> 1498,1465
  (road city-loc-423 city-loc-250)
  (= (road-length city-loc-423 city-loc-250) 16)
  ; 1498,1465 -> 1474,1311
  (road city-loc-250 city-loc-423)
  (= (road-length city-loc-250 city-loc-423) 16)
  ; 2507,2378 -> 2420,2517
  (road city-loc-424 city-loc-8)
  (= (road-length city-loc-424 city-loc-8) 17)
  ; 2420,2517 -> 2507,2378
  (road city-loc-8 city-loc-424)
  (= (road-length city-loc-8 city-loc-424) 17)
  ; 2507,2378 -> 2341,2454
  (road city-loc-424 city-loc-310)
  (= (road-length city-loc-424 city-loc-310) 19)
  ; 2341,2454 -> 2507,2378
  (road city-loc-310 city-loc-424)
  (= (road-length city-loc-310 city-loc-424) 19)
  ; 2507,2378 -> 2590,2244
  (road city-loc-424 city-loc-335)
  (= (road-length city-loc-424 city-loc-335) 16)
  ; 2590,2244 -> 2507,2378
  (road city-loc-335 city-loc-424)
  (= (road-length city-loc-335 city-loc-424) 16)
  ; 787,2602 -> 733,2703
  (road city-loc-425 city-loc-5)
  (= (road-length city-loc-425 city-loc-5) 12)
  ; 733,2703 -> 787,2602
  (road city-loc-5 city-loc-425)
  (= (road-length city-loc-5 city-loc-425) 12)
  ; 787,2602 -> 598,2554
  (road city-loc-425 city-loc-68)
  (= (road-length city-loc-425 city-loc-68) 20)
  ; 598,2554 -> 787,2602
  (road city-loc-68 city-loc-425)
  (= (road-length city-loc-68 city-loc-425) 20)
  ; 787,2602 -> 883,2503
  (road city-loc-425 city-loc-348)
  (= (road-length city-loc-425 city-loc-348) 14)
  ; 883,2503 -> 787,2602
  (road city-loc-348 city-loc-425)
  (= (road-length city-loc-348 city-loc-425) 14)
  ; 2172,3216 -> 2107,3316
  (road city-loc-426 city-loc-258)
  (= (road-length city-loc-426 city-loc-258) 12)
  ; 2107,3316 -> 2172,3216
  (road city-loc-258 city-loc-426)
  (= (road-length city-loc-258 city-loc-426) 12)
  ; 2172,3216 -> 2235,3084
  (road city-loc-426 city-loc-319)
  (= (road-length city-loc-426 city-loc-319) 15)
  ; 2235,3084 -> 2172,3216
  (road city-loc-319 city-loc-426)
  (= (road-length city-loc-319 city-loc-426) 15)
  ; 2489,655 -> 2592,779
  (road city-loc-427 city-loc-78)
  (= (road-length city-loc-427 city-loc-78) 17)
  ; 2592,779 -> 2489,655
  (road city-loc-78 city-loc-427)
  (= (road-length city-loc-78 city-loc-427) 17)
  ; 2489,655 -> 2304,708
  (road city-loc-427 city-loc-132)
  (= (road-length city-loc-427 city-loc-132) 20)
  ; 2304,708 -> 2489,655
  (road city-loc-132 city-loc-427)
  (= (road-length city-loc-132 city-loc-427) 20)
  ; 2489,655 -> 2472,833
  (road city-loc-427 city-loc-218)
  (= (road-length city-loc-427 city-loc-218) 18)
  ; 2472,833 -> 2489,655
  (road city-loc-218 city-loc-427)
  (= (road-length city-loc-218 city-loc-427) 18)
  ; 1750,928 -> 1835,994
  (road city-loc-428 city-loc-40)
  (= (road-length city-loc-428 city-loc-40) 11)
  ; 1835,994 -> 1750,928
  (road city-loc-40 city-loc-428)
  (= (road-length city-loc-40 city-loc-428) 11)
  ; 1750,928 -> 1636,910
  (road city-loc-428 city-loc-210)
  (= (road-length city-loc-428 city-loc-210) 12)
  ; 1636,910 -> 1750,928
  (road city-loc-210 city-loc-428)
  (= (road-length city-loc-210 city-loc-428) 12)
  ; 1750,928 -> 1696,791
  (road city-loc-428 city-loc-380)
  (= (road-length city-loc-428 city-loc-380) 15)
  ; 1696,791 -> 1750,928
  (road city-loc-380 city-loc-428)
  (= (road-length city-loc-380 city-loc-428) 15)
  ; 1673,122 -> 1846,127
  (road city-loc-429 city-loc-192)
  (= (road-length city-loc-429 city-loc-192) 18)
  ; 1846,127 -> 1673,122
  (road city-loc-192 city-loc-429)
  (= (road-length city-loc-192 city-loc-429) 18)
  ; 1673,122 -> 1680,235
  (road city-loc-429 city-loc-317)
  (= (road-length city-loc-429 city-loc-317) 12)
  ; 1680,235 -> 1673,122
  (road city-loc-317 city-loc-429)
  (= (road-length city-loc-317 city-loc-429) 12)
  ; 1835,2127 -> 1883,2274
  (road city-loc-430 city-loc-6)
  (= (road-length city-loc-430 city-loc-6) 16)
  ; 1883,2274 -> 1835,2127
  (road city-loc-6 city-loc-430)
  (= (road-length city-loc-6 city-loc-430) 16)
  ; 1835,2127 -> 1661,2214
  (road city-loc-430 city-loc-98)
  (= (road-length city-loc-430 city-loc-98) 20)
  ; 1661,2214 -> 1835,2127
  (road city-loc-98 city-loc-430)
  (= (road-length city-loc-98 city-loc-430) 20)
  ; 1835,2127 -> 1847,1951
  (road city-loc-430 city-loc-275)
  (= (road-length city-loc-430 city-loc-275) 18)
  ; 1847,1951 -> 1835,2127
  (road city-loc-275 city-loc-430)
  (= (road-length city-loc-275 city-loc-430) 18)
  ; 1740,1983 -> 1680,1817
  (road city-loc-431 city-loc-112)
  (= (road-length city-loc-431 city-loc-112) 18)
  ; 1680,1817 -> 1740,1983
  (road city-loc-112 city-loc-431)
  (= (road-length city-loc-112 city-loc-431) 18)
  ; 1740,1983 -> 1651,1920
  (road city-loc-431 city-loc-136)
  (= (road-length city-loc-431 city-loc-136) 11)
  ; 1651,1920 -> 1740,1983
  (road city-loc-136 city-loc-431)
  (= (road-length city-loc-136 city-loc-431) 11)
  ; 1740,1983 -> 1847,1951
  (road city-loc-431 city-loc-275)
  (= (road-length city-loc-431 city-loc-275) 12)
  ; 1847,1951 -> 1740,1983
  (road city-loc-275 city-loc-431)
  (= (road-length city-loc-275 city-loc-431) 12)
  ; 1740,1983 -> 1575,2061
  (road city-loc-431 city-loc-334)
  (= (road-length city-loc-431 city-loc-334) 19)
  ; 1575,2061 -> 1740,1983
  (road city-loc-334 city-loc-431)
  (= (road-length city-loc-334 city-loc-431) 19)
  ; 1740,1983 -> 1835,2127
  (road city-loc-431 city-loc-430)
  (= (road-length city-loc-431 city-loc-430) 18)
  ; 1835,2127 -> 1740,1983
  (road city-loc-430 city-loc-431)
  (= (road-length city-loc-430 city-loc-431) 18)
  ; 2658,3153 -> 2559,3111
  (road city-loc-432 city-loc-23)
  (= (road-length city-loc-432 city-loc-23) 11)
  ; 2559,3111 -> 2658,3153
  (road city-loc-23 city-loc-432)
  (= (road-length city-loc-23 city-loc-432) 11)
  ; 2658,3153 -> 2721,3310
  (road city-loc-432 city-loc-58)
  (= (road-length city-loc-432 city-loc-58) 17)
  ; 2721,3310 -> 2658,3153
  (road city-loc-58 city-loc-432)
  (= (road-length city-loc-58 city-loc-432) 17)
  ; 2658,3153 -> 2815,3110
  (road city-loc-432 city-loc-285)
  (= (road-length city-loc-432 city-loc-285) 17)
  ; 2815,3110 -> 2658,3153
  (road city-loc-285 city-loc-432)
  (= (road-length city-loc-285 city-loc-432) 17)
  ; 2480,1087 -> 2380,1104
  (road city-loc-433 city-loc-12)
  (= (road-length city-loc-433 city-loc-12) 11)
  ; 2380,1104 -> 2480,1087
  (road city-loc-12 city-loc-433)
  (= (road-length city-loc-12 city-loc-433) 11)
  ; 2480,1087 -> 2461,1221
  (road city-loc-433 city-loc-301)
  (= (road-length city-loc-433 city-loc-301) 14)
  ; 2461,1221 -> 2480,1087
  (road city-loc-301 city-loc-433)
  (= (road-length city-loc-301 city-loc-433) 14)
  ; 2480,1087 -> 2433,999
  (road city-loc-433 city-loc-347)
  (= (road-length city-loc-433 city-loc-347) 10)
  ; 2433,999 -> 2480,1087
  (road city-loc-347 city-loc-433)
  (= (road-length city-loc-347 city-loc-433) 10)
  ; 2480,1087 -> 2606,1089
  (road city-loc-433 city-loc-405)
  (= (road-length city-loc-433 city-loc-405) 13)
  ; 2606,1089 -> 2480,1087
  (road city-loc-405 city-loc-433)
  (= (road-length city-loc-405 city-loc-433) 13)
  ; 2558,511 -> 2464,344
  (road city-loc-434 city-loc-67)
  (= (road-length city-loc-434 city-loc-67) 20)
  ; 2464,344 -> 2558,511
  (road city-loc-67 city-loc-434)
  (= (road-length city-loc-67 city-loc-434) 20)
  ; 2558,511 -> 2426,450
  (road city-loc-434 city-loc-266)
  (= (road-length city-loc-434 city-loc-266) 15)
  ; 2426,450 -> 2558,511
  (road city-loc-266 city-loc-434)
  (= (road-length city-loc-266 city-loc-434) 15)
  ; 2558,511 -> 2618,333
  (road city-loc-434 city-loc-294)
  (= (road-length city-loc-434 city-loc-294) 19)
  ; 2618,333 -> 2558,511
  (road city-loc-294 city-loc-434)
  (= (road-length city-loc-294 city-loc-434) 19)
  ; 2558,511 -> 2489,655
  (road city-loc-434 city-loc-427)
  (= (road-length city-loc-434 city-loc-427) 16)
  ; 2489,655 -> 2558,511
  (road city-loc-427 city-loc-434)
  (= (road-length city-loc-427 city-loc-434) 16)
  ; 614,1864 -> 482,1927
  (road city-loc-435 city-loc-107)
  (= (road-length city-loc-435 city-loc-107) 15)
  ; 482,1927 -> 614,1864
  (road city-loc-107 city-loc-435)
  (= (road-length city-loc-107 city-loc-435) 15)
  ; 614,1864 -> 708,1790
  (road city-loc-435 city-loc-221)
  (= (road-length city-loc-435 city-loc-221) 12)
  ; 708,1790 -> 614,1864
  (road city-loc-221 city-loc-435)
  (= (road-length city-loc-221 city-loc-435) 12)
  ; 614,1864 -> 753,1983
  (road city-loc-435 city-loc-343)
  (= (road-length city-loc-435 city-loc-343) 19)
  ; 753,1983 -> 614,1864
  (road city-loc-343 city-loc-435)
  (= (road-length city-loc-343 city-loc-435) 19)
  ; 1540,2172 -> 1661,2214
  (road city-loc-436 city-loc-98)
  (= (road-length city-loc-436 city-loc-98) 13)
  ; 1661,2214 -> 1540,2172
  (road city-loc-98 city-loc-436)
  (= (road-length city-loc-98 city-loc-436) 13)
  ; 1540,2172 -> 1429,2147
  (road city-loc-436 city-loc-203)
  (= (road-length city-loc-436 city-loc-203) 12)
  ; 1429,2147 -> 1540,2172
  (road city-loc-203 city-loc-436)
  (= (road-length city-loc-203 city-loc-436) 12)
  ; 1540,2172 -> 1513,2289
  (road city-loc-436 city-loc-271)
  (= (road-length city-loc-436 city-loc-271) 12)
  ; 1513,2289 -> 1540,2172
  (road city-loc-271 city-loc-436)
  (= (road-length city-loc-271 city-loc-436) 12)
  ; 1540,2172 -> 1575,2061
  (road city-loc-436 city-loc-334)
  (= (road-length city-loc-436 city-loc-334) 12)
  ; 1575,2061 -> 1540,2172
  (road city-loc-334 city-loc-436)
  (= (road-length city-loc-334 city-loc-436) 12)
  ; 2190,1550 -> 2218,1375
  (road city-loc-437 city-loc-60)
  (= (road-length city-loc-437 city-loc-60) 18)
  ; 2218,1375 -> 2190,1550
  (road city-loc-60 city-loc-437)
  (= (road-length city-loc-60 city-loc-437) 18)
  ; 2190,1550 -> 2313,1532
  (road city-loc-437 city-loc-130)
  (= (road-length city-loc-437 city-loc-130) 13)
  ; 2313,1532 -> 2190,1550
  (road city-loc-130 city-loc-437)
  (= (road-length city-loc-130 city-loc-437) 13)
  ; 2190,1550 -> 2324,1677
  (road city-loc-437 city-loc-161)
  (= (road-length city-loc-437 city-loc-161) 19)
  ; 2324,1677 -> 2190,1550
  (road city-loc-161 city-loc-437)
  (= (road-length city-loc-161 city-loc-437) 19)
  ; 2190,1550 -> 2095,1634
  (road city-loc-437 city-loc-346)
  (= (road-length city-loc-437 city-loc-346) 13)
  ; 2095,1634 -> 2190,1550
  (road city-loc-346 city-loc-437)
  (= (road-length city-loc-346 city-loc-437) 13)
  ; 2190,1550 -> 2004,1550
  (road city-loc-437 city-loc-398)
  (= (road-length city-loc-437 city-loc-398) 19)
  ; 2004,1550 -> 2190,1550
  (road city-loc-398 city-loc-437)
  (= (road-length city-loc-398 city-loc-437) 19)
  ; 11,1612 -> 114,1662
  (road city-loc-438 city-loc-75)
  (= (road-length city-loc-438 city-loc-75) 12)
  ; 114,1662 -> 11,1612
  (road city-loc-75 city-loc-438)
  (= (road-length city-loc-75 city-loc-438) 12)
  ; 11,1612 -> 77,1519
  (road city-loc-438 city-loc-311)
  (= (road-length city-loc-438 city-loc-311) 12)
  ; 77,1519 -> 11,1612
  (road city-loc-311 city-loc-438)
  (= (road-length city-loc-311 city-loc-438) 12)
  ; 1516,2996 -> 1497,2871
  (road city-loc-439 city-loc-31)
  (= (road-length city-loc-439 city-loc-31) 13)
  ; 1497,2871 -> 1516,2996
  (road city-loc-31 city-loc-439)
  (= (road-length city-loc-31 city-loc-439) 13)
  ; 1516,2996 -> 1658,3007
  (road city-loc-439 city-loc-186)
  (= (road-length city-loc-439 city-loc-186) 15)
  ; 1658,3007 -> 1516,2996
  (road city-loc-186 city-loc-439)
  (= (road-length city-loc-186 city-loc-439) 15)
  ; 1516,2996 -> 1394,2917
  (road city-loc-439 city-loc-189)
  (= (road-length city-loc-439 city-loc-189) 15)
  ; 1394,2917 -> 1516,2996
  (road city-loc-189 city-loc-439)
  (= (road-length city-loc-189 city-loc-439) 15)
  ; 1516,2996 -> 1618,3154
  (road city-loc-439 city-loc-344)
  (= (road-length city-loc-439 city-loc-344) 19)
  ; 1618,3154 -> 1516,2996
  (road city-loc-344 city-loc-439)
  (= (road-length city-loc-344 city-loc-439) 19)
  ; 2947,1603 -> 2984,1418
  (road city-loc-440 city-loc-42)
  (= (road-length city-loc-440 city-loc-42) 19)
  ; 2984,1418 -> 2947,1603
  (road city-loc-42 city-loc-440)
  (= (road-length city-loc-42 city-loc-440) 19)
  ; 2947,1603 -> 2865,1712
  (road city-loc-440 city-loc-47)
  (= (road-length city-loc-440 city-loc-47) 14)
  ; 2865,1712 -> 2947,1603
  (road city-loc-47 city-loc-440)
  (= (road-length city-loc-47 city-loc-440) 14)
  ; 2947,1603 -> 3082,1518
  (road city-loc-440 city-loc-160)
  (= (road-length city-loc-440 city-loc-160) 16)
  ; 3082,1518 -> 2947,1603
  (road city-loc-160 city-loc-440)
  (= (road-length city-loc-160 city-loc-440) 16)
  ; 2947,1603 -> 2895,1507
  (road city-loc-440 city-loc-370)
  (= (road-length city-loc-440 city-loc-370) 11)
  ; 2895,1507 -> 2947,1603
  (road city-loc-370 city-loc-440)
  (= (road-length city-loc-370 city-loc-440) 11)
  ; 2947,1603 -> 3028,1662
  (road city-loc-440 city-loc-404)
  (= (road-length city-loc-440 city-loc-404) 10)
  ; 3028,1662 -> 2947,1603
  (road city-loc-404 city-loc-440)
  (= (road-length city-loc-404 city-loc-440) 10)
  ; 3373,1015 -> 3371,1131
  (road city-loc-441 city-loc-128)
  (= (road-length city-loc-441 city-loc-128) 12)
  ; 3371,1131 -> 3373,1015
  (road city-loc-128 city-loc-441)
  (= (road-length city-loc-128 city-loc-441) 12)
  ; 2918,3346 -> 2908,3240
  (road city-loc-442 city-loc-27)
  (= (road-length city-loc-442 city-loc-27) 11)
  ; 2908,3240 -> 2918,3346
  (road city-loc-27 city-loc-442)
  (= (road-length city-loc-27 city-loc-442) 11)
  ; 2918,3346 -> 3015,3323
  (road city-loc-442 city-loc-222)
  (= (road-length city-loc-442 city-loc-222) 10)
  ; 3015,3323 -> 2918,3346
  (road city-loc-222 city-loc-442)
  (= (road-length city-loc-222 city-loc-442) 10)
  ; 2918,3346 -> 3055,3225
  (road city-loc-442 city-loc-292)
  (= (road-length city-loc-442 city-loc-292) 19)
  ; 3055,3225 -> 2918,3346
  (road city-loc-292 city-loc-442)
  (= (road-length city-loc-292 city-loc-442) 19)
  ; 24,202 -> 155,124
  (road city-loc-443 city-loc-114)
  (= (road-length city-loc-443 city-loc-114) 16)
  ; 155,124 -> 24,202
  (road city-loc-114 city-loc-443)
  (= (road-length city-loc-114 city-loc-443) 16)
  ; 24,202 -> 3,85
  (road city-loc-443 city-loc-280)
  (= (road-length city-loc-443 city-loc-280) 12)
  ; 3,85 -> 24,202
  (road city-loc-280 city-loc-443)
  (= (road-length city-loc-280 city-loc-443) 12)
  ; 24,202 -> 118,235
  (road city-loc-443 city-loc-353)
  (= (road-length city-loc-443 city-loc-353) 10)
  ; 118,235 -> 24,202
  (road city-loc-353 city-loc-443)
  (= (road-length city-loc-353 city-loc-443) 10)
  ; 24,202 -> 23,381
  (road city-loc-443 city-loc-383)
  (= (road-length city-loc-443 city-loc-383) 18)
  ; 23,381 -> 24,202
  (road city-loc-383 city-loc-443)
  (= (road-length city-loc-383 city-loc-443) 18)
  ; 2683,2389 -> 2794,2456
  (road city-loc-444 city-loc-118)
  (= (road-length city-loc-444 city-loc-118) 13)
  ; 2794,2456 -> 2683,2389
  (road city-loc-118 city-loc-444)
  (= (road-length city-loc-118 city-loc-444) 13)
  ; 2683,2389 -> 2596,2558
  (road city-loc-444 city-loc-207)
  (= (road-length city-loc-444 city-loc-207) 19)
  ; 2596,2558 -> 2683,2389
  (road city-loc-207 city-loc-444)
  (= (road-length city-loc-207 city-loc-444) 19)
  ; 2683,2389 -> 2772,2268
  (road city-loc-444 city-loc-237)
  (= (road-length city-loc-444 city-loc-237) 15)
  ; 2772,2268 -> 2683,2389
  (road city-loc-237 city-loc-444)
  (= (road-length city-loc-237 city-loc-444) 15)
  ; 2683,2389 -> 2590,2244
  (road city-loc-444 city-loc-335)
  (= (road-length city-loc-444 city-loc-335) 18)
  ; 2590,2244 -> 2683,2389
  (road city-loc-335 city-loc-444)
  (= (road-length city-loc-335 city-loc-444) 18)
  ; 2683,2389 -> 2507,2378
  (road city-loc-444 city-loc-424)
  (= (road-length city-loc-444 city-loc-424) 18)
  ; 2507,2378 -> 2683,2389
  (road city-loc-424 city-loc-444)
  (= (road-length city-loc-424 city-loc-444) 18)
  ; 218,1299 -> 159,1423
  (road city-loc-445 city-loc-56)
  (= (road-length city-loc-445 city-loc-56) 14)
  ; 159,1423 -> 218,1299
  (road city-loc-56 city-loc-445)
  (= (road-length city-loc-56 city-loc-445) 14)
  ; 218,1299 -> 134,1214
  (road city-loc-445 city-loc-195)
  (= (road-length city-loc-445 city-loc-195) 12)
  ; 134,1214 -> 218,1299
  (road city-loc-195 city-loc-445)
  (= (road-length city-loc-195 city-loc-445) 12)
  ; 218,1299 -> 331,1262
  (road city-loc-445 city-loc-408)
  (= (road-length city-loc-445 city-loc-408) 12)
  ; 331,1262 -> 218,1299
  (road city-loc-408 city-loc-445)
  (= (road-length city-loc-408 city-loc-445) 12)
  ; 278,1675 -> 114,1662
  (road city-loc-446 city-loc-75)
  (= (road-length city-loc-446 city-loc-75) 17)
  ; 114,1662 -> 278,1675
  (road city-loc-75 city-loc-446)
  (= (road-length city-loc-75 city-loc-446) 17)
  ; 278,1675 -> 403,1525
  (road city-loc-446 city-loc-91)
  (= (road-length city-loc-446 city-loc-91) 20)
  ; 403,1525 -> 278,1675
  (road city-loc-91 city-loc-446)
  (= (road-length city-loc-91 city-loc-446) 20)
  ; 278,1675 -> 368,1728
  (road city-loc-446 city-loc-106)
  (= (road-length city-loc-446 city-loc-106) 11)
  ; 368,1728 -> 278,1675
  (road city-loc-106 city-loc-446)
  (= (road-length city-loc-106 city-loc-446) 11)
  ; 278,1675 -> 276,1857
  (road city-loc-446 city-loc-122)
  (= (road-length city-loc-446 city-loc-122) 19)
  ; 276,1857 -> 278,1675
  (road city-loc-122 city-loc-446)
  (= (road-length city-loc-122 city-loc-446) 19)
  ; 278,1675 -> 253,1565
  (road city-loc-446 city-loc-368)
  (= (road-length city-loc-446 city-loc-368) 12)
  ; 253,1565 -> 278,1675
  (road city-loc-368 city-loc-446)
  (= (road-length city-loc-368 city-loc-446) 12)
  ; 278,1675 -> 430,1650
  (road city-loc-446 city-loc-421)
  (= (road-length city-loc-446 city-loc-421) 16)
  ; 430,1650 -> 278,1675
  (road city-loc-421 city-loc-446)
  (= (road-length city-loc-421 city-loc-446) 16)
  ; 1279,11 -> 1463,9
  (road city-loc-447 city-loc-164)
  (= (road-length city-loc-447 city-loc-164) 19)
  ; 1463,9 -> 1279,11
  (road city-loc-164 city-loc-447)
  (= (road-length city-loc-164 city-loc-447) 19)
  ; 1499,1624 -> 1519,1729
  (road city-loc-448 city-loc-190)
  (= (road-length city-loc-448 city-loc-190) 11)
  ; 1519,1729 -> 1499,1624
  (road city-loc-190 city-loc-448)
  (= (road-length city-loc-190 city-loc-448) 11)
  ; 1499,1624 -> 1498,1465
  (road city-loc-448 city-loc-250)
  (= (road-length city-loc-448 city-loc-250) 16)
  ; 1498,1465 -> 1499,1624
  (road city-loc-250 city-loc-448)
  (= (road-length city-loc-250 city-loc-448) 16)
  ; 1499,1624 -> 1424,1535
  (road city-loc-448 city-loc-413)
  (= (road-length city-loc-448 city-loc-413) 12)
  ; 1424,1535 -> 1499,1624
  (road city-loc-413 city-loc-448)
  (= (road-length city-loc-413 city-loc-448) 12)
  ; 438,31 -> 509,180
  (road city-loc-449 city-loc-73)
  (= (road-length city-loc-449 city-loc-73) 17)
  ; 509,180 -> 438,31
  (road city-loc-73 city-loc-449)
  (= (road-length city-loc-73 city-loc-449) 17)
  ; 438,31 -> 343,138
  (road city-loc-449 city-loc-340)
  (= (road-length city-loc-449 city-loc-340) 15)
  ; 343,138 -> 438,31
  (road city-loc-340 city-loc-449)
  (= (road-length city-loc-340 city-loc-449) 15)
  ; 1588,1558 -> 1519,1729
  (road city-loc-450 city-loc-190)
  (= (road-length city-loc-450 city-loc-190) 19)
  ; 1519,1729 -> 1588,1558
  (road city-loc-190 city-loc-450)
  (= (road-length city-loc-190 city-loc-450) 19)
  ; 1588,1558 -> 1498,1465
  (road city-loc-450 city-loc-250)
  (= (road-length city-loc-450 city-loc-250) 13)
  ; 1498,1465 -> 1588,1558
  (road city-loc-250 city-loc-450)
  (= (road-length city-loc-250 city-loc-450) 13)
  ; 1588,1558 -> 1768,1548
  (road city-loc-450 city-loc-385)
  (= (road-length city-loc-450 city-loc-385) 18)
  ; 1768,1548 -> 1588,1558
  (road city-loc-385 city-loc-450)
  (= (road-length city-loc-385 city-loc-450) 18)
  ; 1588,1558 -> 1424,1535
  (road city-loc-450 city-loc-413)
  (= (road-length city-loc-450 city-loc-413) 17)
  ; 1424,1535 -> 1588,1558
  (road city-loc-413 city-loc-450)
  (= (road-length city-loc-413 city-loc-450) 17)
  ; 1588,1558 -> 1499,1624
  (road city-loc-450 city-loc-448)
  (= (road-length city-loc-450 city-loc-448) 12)
  ; 1499,1624 -> 1588,1558
  (road city-loc-448 city-loc-450)
  (= (road-length city-loc-448 city-loc-450) 12)
  ; 1938,2178 -> 1883,2274
  (road city-loc-451 city-loc-6)
  (= (road-length city-loc-451 city-loc-6) 12)
  ; 1883,2274 -> 1938,2178
  (road city-loc-6 city-loc-451)
  (= (road-length city-loc-6 city-loc-451) 12)
  ; 1938,2178 -> 2069,2094
  (road city-loc-451 city-loc-223)
  (= (road-length city-loc-451 city-loc-223) 16)
  ; 2069,2094 -> 1938,2178
  (road city-loc-223 city-loc-451)
  (= (road-length city-loc-223 city-loc-451) 16)
  ; 1938,2178 -> 2082,2243
  (road city-loc-451 city-loc-264)
  (= (road-length city-loc-451 city-loc-264) 16)
  ; 2082,2243 -> 1938,2178
  (road city-loc-264 city-loc-451)
  (= (road-length city-loc-264 city-loc-451) 16)
  ; 1938,2178 -> 1835,2127
  (road city-loc-451 city-loc-430)
  (= (road-length city-loc-451 city-loc-430) 12)
  ; 1835,2127 -> 1938,2178
  (road city-loc-430 city-loc-451)
  (= (road-length city-loc-430 city-loc-451) 12)
  ; 2034,1214 -> 1941,1107
  (road city-loc-452 city-loc-2)
  (= (road-length city-loc-452 city-loc-2) 15)
  ; 1941,1107 -> 2034,1214
  (road city-loc-2 city-loc-452)
  (= (road-length city-loc-2 city-loc-452) 15)
  ; 2034,1214 -> 1997,1341
  (road city-loc-452 city-loc-61)
  (= (road-length city-loc-452 city-loc-61) 14)
  ; 1997,1341 -> 2034,1214
  (road city-loc-61 city-loc-452)
  (= (road-length city-loc-61 city-loc-452) 14)
  ; 2034,1214 -> 1934,1263
  (road city-loc-452 city-loc-81)
  (= (road-length city-loc-452 city-loc-81) 12)
  ; 1934,1263 -> 2034,1214
  (road city-loc-81 city-loc-452)
  (= (road-length city-loc-81 city-loc-452) 12)
  ; 2034,1214 -> 2151,1188
  (road city-loc-452 city-loc-359)
  (= (road-length city-loc-452 city-loc-359) 12)
  ; 2151,1188 -> 2034,1214
  (road city-loc-359 city-loc-452)
  (= (road-length city-loc-359 city-loc-452) 12)
  ; 3048,2852 -> 3193,2857
  (road city-loc-453 city-loc-36)
  (= (road-length city-loc-453 city-loc-36) 15)
  ; 3193,2857 -> 3048,2852
  (road city-loc-36 city-loc-453)
  (= (road-length city-loc-36 city-loc-453) 15)
  ; 3048,2852 -> 3100,2760
  (road city-loc-453 city-loc-83)
  (= (road-length city-loc-453 city-loc-83) 11)
  ; 3100,2760 -> 3048,2852
  (road city-loc-83 city-loc-453)
  (= (road-length city-loc-83 city-loc-453) 11)
  ; 3048,2852 -> 2930,2863
  (road city-loc-453 city-loc-209)
  (= (road-length city-loc-453 city-loc-209) 12)
  ; 2930,2863 -> 3048,2852
  (road city-loc-209 city-loc-453)
  (= (road-length city-loc-209 city-loc-453) 12)
  ; 2122,1879 -> 2185,2025
  (road city-loc-454 city-loc-163)
  (= (road-length city-loc-454 city-loc-163) 16)
  ; 2185,2025 -> 2122,1879
  (road city-loc-163 city-loc-454)
  (= (road-length city-loc-163 city-loc-454) 16)
  ; 2122,1879 -> 2242,1774
  (road city-loc-454 city-loc-185)
  (= (road-length city-loc-454 city-loc-185) 16)
  ; 2242,1774 -> 2122,1879
  (road city-loc-185 city-loc-454)
  (= (road-length city-loc-185 city-loc-454) 16)
  ; 2122,1879 -> 1979,1788
  (road city-loc-454 city-loc-369)
  (= (road-length city-loc-454 city-loc-369) 17)
  ; 1979,1788 -> 2122,1879
  (road city-loc-369 city-loc-454)
  (= (road-length city-loc-369 city-loc-454) 17)
  ; 2011,2890 -> 1991,2741
  (road city-loc-455 city-loc-50)
  (= (road-length city-loc-455 city-loc-50) 15)
  ; 1991,2741 -> 2011,2890
  (road city-loc-50 city-loc-455)
  (= (road-length city-loc-50 city-loc-455) 15)
  ; 2011,2890 -> 1891,2848
  (road city-loc-455 city-loc-113)
  (= (road-length city-loc-455 city-loc-113) 13)
  ; 1891,2848 -> 2011,2890
  (road city-loc-113 city-loc-455)
  (= (road-length city-loc-113 city-loc-455) 13)
  ; 2011,2890 -> 2144,2857
  (road city-loc-455 city-loc-187)
  (= (road-length city-loc-455 city-loc-187) 14)
  ; 2144,2857 -> 2011,2890
  (road city-loc-187 city-loc-455)
  (= (road-length city-loc-187 city-loc-455) 14)
  ; 2011,2890 -> 2094,2959
  (road city-loc-455 city-loc-241)
  (= (road-length city-loc-455 city-loc-241) 11)
  ; 2094,2959 -> 2011,2890
  (road city-loc-241 city-loc-455)
  (= (road-length city-loc-241 city-loc-455) 11)
  ; 1038,1761 -> 963,1670
  (road city-loc-456 city-loc-25)
  (= (road-length city-loc-456 city-loc-25) 12)
  ; 963,1670 -> 1038,1761
  (road city-loc-25 city-loc-456)
  (= (road-length city-loc-25 city-loc-456) 12)
  ; 1038,1761 -> 1139,1627
  (road city-loc-456 city-loc-196)
  (= (road-length city-loc-456 city-loc-196) 17)
  ; 1139,1627 -> 1038,1761
  (road city-loc-196 city-loc-456)
  (= (road-length city-loc-196 city-loc-456) 17)
  ; 1038,1761 -> 1171,1754
  (road city-loc-456 city-loc-253)
  (= (road-length city-loc-456 city-loc-253) 14)
  ; 1171,1754 -> 1038,1761
  (road city-loc-253 city-loc-456)
  (= (road-length city-loc-253 city-loc-456) 14)
  ; 3162,2660 -> 3100,2760
  (road city-loc-457 city-loc-83)
  (= (road-length city-loc-457 city-loc-83) 12)
  ; 3100,2760 -> 3162,2660
  (road city-loc-83 city-loc-457)
  (= (road-length city-loc-83 city-loc-457) 12)
  ; 3162,2660 -> 2985,2618
  (road city-loc-457 city-loc-172)
  (= (road-length city-loc-457 city-loc-172) 19)
  ; 2985,2618 -> 3162,2660
  (road city-loc-172 city-loc-457)
  (= (road-length city-loc-172 city-loc-457) 19)
  ; 3162,2660 -> 3263,2654
  (road city-loc-457 city-loc-206)
  (= (road-length city-loc-457 city-loc-206) 11)
  ; 3263,2654 -> 3162,2660
  (road city-loc-206 city-loc-457)
  (= (road-length city-loc-206 city-loc-457) 11)
  ; 2342,3029 -> 2437,2993
  (road city-loc-458 city-loc-39)
  (= (road-length city-loc-458 city-loc-39) 11)
  ; 2437,2993 -> 2342,3029
  (road city-loc-39 city-loc-458)
  (= (road-length city-loc-39 city-loc-458) 11)
  ; 2342,3029 -> 2404,3163
  (road city-loc-458 city-loc-168)
  (= (road-length city-loc-458 city-loc-168) 15)
  ; 2404,3163 -> 2342,3029
  (road city-loc-168 city-loc-458)
  (= (road-length city-loc-168 city-loc-458) 15)
  ; 2342,3029 -> 2247,2884
  (road city-loc-458 city-loc-230)
  (= (road-length city-loc-458 city-loc-230) 18)
  ; 2247,2884 -> 2342,3029
  (road city-loc-230 city-loc-458)
  (= (road-length city-loc-230 city-loc-458) 18)
  ; 2342,3029 -> 2235,3084
  (road city-loc-458 city-loc-319)
  (= (road-length city-loc-458 city-loc-319) 12)
  ; 2235,3084 -> 2342,3029
  (road city-loc-319 city-loc-458)
  (= (road-length city-loc-319 city-loc-458) 12)
  ; 2497,2206 -> 2468,2101
  (road city-loc-459 city-loc-272)
  (= (road-length city-loc-459 city-loc-272) 11)
  ; 2468,2101 -> 2497,2206
  (road city-loc-272 city-loc-459)
  (= (road-length city-loc-272 city-loc-459) 11)
  ; 2497,2206 -> 2590,2244
  (road city-loc-459 city-loc-335)
  (= (road-length city-loc-459 city-loc-335) 10)
  ; 2590,2244 -> 2497,2206
  (road city-loc-335 city-loc-459)
  (= (road-length city-loc-335 city-loc-459) 10)
  ; 2497,2206 -> 2507,2378
  (road city-loc-459 city-loc-424)
  (= (road-length city-loc-459 city-loc-424) 18)
  ; 2507,2378 -> 2497,2206
  (road city-loc-424 city-loc-459)
  (= (road-length city-loc-424 city-loc-459) 18)
  ; 1557,276 -> 1480,169
  (road city-loc-460 city-loc-92)
  (= (road-length city-loc-460 city-loc-92) 14)
  ; 1480,169 -> 1557,276
  (road city-loc-92 city-loc-460)
  (= (road-length city-loc-92 city-loc-460) 14)
  ; 1557,276 -> 1482,370
  (road city-loc-460 city-loc-94)
  (= (road-length city-loc-460 city-loc-94) 12)
  ; 1482,370 -> 1557,276
  (road city-loc-94 city-loc-460)
  (= (road-length city-loc-94 city-loc-460) 12)
  ; 1557,276 -> 1680,235
  (road city-loc-460 city-loc-317)
  (= (road-length city-loc-460 city-loc-317) 13)
  ; 1680,235 -> 1557,276
  (road city-loc-317 city-loc-460)
  (= (road-length city-loc-317 city-loc-460) 13)
  ; 1557,276 -> 1390,265
  (road city-loc-460 city-loc-322)
  (= (road-length city-loc-460 city-loc-322) 17)
  ; 1390,265 -> 1557,276
  (road city-loc-322 city-loc-460)
  (= (road-length city-loc-322 city-loc-460) 17)
  ; 1557,276 -> 1673,122
  (road city-loc-460 city-loc-429)
  (= (road-length city-loc-460 city-loc-429) 20)
  ; 1673,122 -> 1557,276
  (road city-loc-429 city-loc-460)
  (= (road-length city-loc-429 city-loc-460) 20)
  ; 1742,475 -> 1638,464
  (road city-loc-461 city-loc-10)
  (= (road-length city-loc-461 city-loc-10) 11)
  ; 1638,464 -> 1742,475
  (road city-loc-10 city-loc-461)
  (= (road-length city-loc-10 city-loc-461) 11)
  ; 1742,475 -> 1896,377
  (road city-loc-461 city-loc-88)
  (= (road-length city-loc-461 city-loc-88) 19)
  ; 1896,377 -> 1742,475
  (road city-loc-88 city-loc-461)
  (= (road-length city-loc-88 city-loc-461) 19)
  ; 1742,475 -> 1869,610
  (road city-loc-461 city-loc-355)
  (= (road-length city-loc-461 city-loc-355) 19)
  ; 1869,610 -> 1742,475
  (road city-loc-355 city-loc-461)
  (= (road-length city-loc-355 city-loc-461) 19)
  ; 2012,2424 -> 1936,2538
  (road city-loc-462 city-loc-24)
  (= (road-length city-loc-462 city-loc-24) 14)
  ; 1936,2538 -> 2012,2424
  (road city-loc-24 city-loc-462)
  (= (road-length city-loc-24 city-loc-462) 14)
  ; 2012,2424 -> 2138,2477
  (road city-loc-462 city-loc-116)
  (= (road-length city-loc-462 city-loc-116) 14)
  ; 2138,2477 -> 2012,2424
  (road city-loc-116 city-loc-462)
  (= (road-length city-loc-116 city-loc-462) 14)
  ; 2012,2424 -> 1904,2401
  (road city-loc-462 city-loc-183)
  (= (road-length city-loc-462 city-loc-183) 11)
  ; 1904,2401 -> 2012,2424
  (road city-loc-183 city-loc-462)
  (= (road-length city-loc-183 city-loc-462) 11)
  ; 2012,2424 -> 2082,2243
  (road city-loc-462 city-loc-264)
  (= (road-length city-loc-462 city-loc-264) 20)
  ; 2082,2243 -> 2012,2424
  (road city-loc-264 city-loc-462)
  (= (road-length city-loc-264 city-loc-462) 20)
  ; 583,437 -> 514,334
  (road city-loc-463 city-loc-133)
  (= (road-length city-loc-463 city-loc-133) 13)
  ; 514,334 -> 583,437
  (road city-loc-133 city-loc-463)
  (= (road-length city-loc-133 city-loc-463) 13)
  ; 583,437 -> 415,511
  (road city-loc-463 city-loc-333)
  (= (road-length city-loc-463 city-loc-333) 19)
  ; 415,511 -> 583,437
  (road city-loc-333 city-loc-463)
  (= (road-length city-loc-333 city-loc-463) 19)
  ; 583,437 -> 532,563
  (road city-loc-463 city-loc-376)
  (= (road-length city-loc-463 city-loc-376) 14)
  ; 532,563 -> 583,437
  (road city-loc-376 city-loc-463)
  (= (road-length city-loc-376 city-loc-463) 14)
  ; 583,437 -> 689,510
  (road city-loc-463 city-loc-391)
  (= (road-length city-loc-463 city-loc-391) 13)
  ; 689,510 -> 583,437
  (road city-loc-391 city-loc-463)
  (= (road-length city-loc-391 city-loc-463) 13)
  ; 1500,1954 -> 1364,1958
  (road city-loc-464 city-loc-115)
  (= (road-length city-loc-464 city-loc-115) 14)
  ; 1364,1958 -> 1500,1954
  (road city-loc-115 city-loc-464)
  (= (road-length city-loc-115 city-loc-464) 14)
  ; 1500,1954 -> 1651,1920
  (road city-loc-464 city-loc-136)
  (= (road-length city-loc-464 city-loc-136) 16)
  ; 1651,1920 -> 1500,1954
  (road city-loc-136 city-loc-464)
  (= (road-length city-loc-136 city-loc-464) 16)
  ; 1500,1954 -> 1422,1843
  (road city-loc-464 city-loc-181)
  (= (road-length city-loc-464 city-loc-181) 14)
  ; 1422,1843 -> 1500,1954
  (road city-loc-181 city-loc-464)
  (= (road-length city-loc-181 city-loc-464) 14)
  ; 1500,1954 -> 1575,2061
  (road city-loc-464 city-loc-334)
  (= (road-length city-loc-464 city-loc-334) 14)
  ; 1575,2061 -> 1500,1954
  (road city-loc-334 city-loc-464)
  (= (road-length city-loc-334 city-loc-464) 14)
  ; 2782,1626 -> 2755,1738
  (road city-loc-465 city-loc-16)
  (= (road-length city-loc-465 city-loc-16) 12)
  ; 2755,1738 -> 2782,1626
  (road city-loc-16 city-loc-465)
  (= (road-length city-loc-16 city-loc-465) 12)
  ; 2782,1626 -> 2865,1712
  (road city-loc-465 city-loc-47)
  (= (road-length city-loc-465 city-loc-47) 12)
  ; 2865,1712 -> 2782,1626
  (road city-loc-47 city-loc-465)
  (= (road-length city-loc-47 city-loc-465) 12)
  ; 2782,1626 -> 2770,1489
  (road city-loc-465 city-loc-166)
  (= (road-length city-loc-465 city-loc-166) 14)
  ; 2770,1489 -> 2782,1626
  (road city-loc-166 city-loc-465)
  (= (road-length city-loc-166 city-loc-465) 14)
  ; 2782,1626 -> 2669,1682
  (road city-loc-465 city-loc-352)
  (= (road-length city-loc-465 city-loc-352) 13)
  ; 2669,1682 -> 2782,1626
  (road city-loc-352 city-loc-465)
  (= (road-length city-loc-352 city-loc-465) 13)
  ; 2782,1626 -> 2895,1507
  (road city-loc-465 city-loc-370)
  (= (road-length city-loc-465 city-loc-370) 17)
  ; 2895,1507 -> 2782,1626
  (road city-loc-370 city-loc-465)
  (= (road-length city-loc-370 city-loc-465) 17)
  ; 2782,1626 -> 2947,1603
  (road city-loc-465 city-loc-440)
  (= (road-length city-loc-465 city-loc-440) 17)
  ; 2947,1603 -> 2782,1626
  (road city-loc-440 city-loc-465)
  (= (road-length city-loc-440 city-loc-465) 17)
  ; 245,2487 -> 347,2521
  (road city-loc-466 city-loc-79)
  (= (road-length city-loc-466 city-loc-79) 11)
  ; 347,2521 -> 245,2487
  (road city-loc-79 city-loc-466)
  (= (road-length city-loc-79 city-loc-466) 11)
  ; 245,2487 -> 260,2362
  (road city-loc-466 city-loc-214)
  (= (road-length city-loc-466 city-loc-214) 13)
  ; 260,2362 -> 245,2487
  (road city-loc-214 city-loc-466)
  (= (road-length city-loc-214 city-loc-466) 13)
  ; 245,2487 -> 95,2516
  (road city-loc-466 city-loc-327)
  (= (road-length city-loc-466 city-loc-327) 16)
  ; 95,2516 -> 245,2487
  (road city-loc-327 city-loc-466)
  (= (road-length city-loc-327 city-loc-466) 16)
  ; 2658,195 -> 2786,183
  (road city-loc-467 city-loc-64)
  (= (road-length city-loc-467 city-loc-64) 13)
  ; 2786,183 -> 2658,195
  (road city-loc-64 city-loc-467)
  (= (road-length city-loc-64 city-loc-467) 13)
  ; 2658,195 -> 2732,76
  (road city-loc-467 city-loc-267)
  (= (road-length city-loc-467 city-loc-267) 14)
  ; 2732,76 -> 2658,195
  (road city-loc-267 city-loc-467)
  (= (road-length city-loc-267 city-loc-467) 14)
  ; 2658,195 -> 2618,333
  (road city-loc-467 city-loc-294)
  (= (road-length city-loc-467 city-loc-294) 15)
  ; 2618,333 -> 2658,195
  (road city-loc-294 city-loc-467)
  (= (road-length city-loc-294 city-loc-467) 15)
  ; 2884,697 -> 2766,699
  (road city-loc-468 city-loc-34)
  (= (road-length city-loc-468 city-loc-34) 12)
  ; 2766,699 -> 2884,697
  (road city-loc-34 city-loc-468)
  (= (road-length city-loc-34 city-loc-468) 12)
  ; 2884,697 -> 2910,543
  (road city-loc-468 city-loc-103)
  (= (road-length city-loc-468 city-loc-103) 16)
  ; 2910,543 -> 2884,697
  (road city-loc-103 city-loc-468)
  (= (road-length city-loc-103 city-loc-468) 16)
  ; 2884,697 -> 2719,801
  (road city-loc-468 city-loc-104)
  (= (road-length city-loc-468 city-loc-104) 20)
  ; 2719,801 -> 2884,697
  (road city-loc-104 city-loc-468)
  (= (road-length city-loc-104 city-loc-468) 20)
  ; 2884,697 -> 2857,815
  (road city-loc-468 city-loc-270)
  (= (road-length city-loc-468 city-loc-270) 13)
  ; 2857,815 -> 2884,697
  (road city-loc-270 city-loc-468)
  (= (road-length city-loc-270 city-loc-468) 13)
  ; 2884,697 -> 3000,677
  (road city-loc-468 city-loc-284)
  (= (road-length city-loc-468 city-loc-284) 12)
  ; 3000,677 -> 2884,697
  (road city-loc-284 city-loc-468)
  (= (road-length city-loc-284 city-loc-468) 12)
  ; 2783,325 -> 2786,183
  (road city-loc-469 city-loc-64)
  (= (road-length city-loc-469 city-loc-64) 15)
  ; 2786,183 -> 2783,325
  (road city-loc-64 city-loc-469)
  (= (road-length city-loc-64 city-loc-469) 15)
  ; 2783,325 -> 2618,333
  (road city-loc-469 city-loc-294)
  (= (road-length city-loc-469 city-loc-294) 17)
  ; 2618,333 -> 2783,325
  (road city-loc-294 city-loc-469)
  (= (road-length city-loc-294 city-loc-469) 17)
  ; 2783,325 -> 2913,432
  (road city-loc-469 city-loc-297)
  (= (road-length city-loc-469 city-loc-297) 17)
  ; 2913,432 -> 2783,325
  (road city-loc-297 city-loc-469)
  (= (road-length city-loc-297 city-loc-469) 17)
  ; 2783,325 -> 2658,195
  (road city-loc-469 city-loc-467)
  (= (road-length city-loc-469 city-loc-467) 18)
  ; 2658,195 -> 2783,325
  (road city-loc-467 city-loc-469)
  (= (road-length city-loc-467 city-loc-469) 18)
  ; 473,2997 -> 453,3116
  (road city-loc-470 city-loc-17)
  (= (road-length city-loc-470 city-loc-17) 13)
  ; 453,3116 -> 473,2997
  (road city-loc-17 city-loc-470)
  (= (road-length city-loc-17 city-loc-470) 13)
  ; 473,2997 -> 611,3118
  (road city-loc-470 city-loc-19)
  (= (road-length city-loc-470 city-loc-19) 19)
  ; 611,3118 -> 473,2997
  (road city-loc-19 city-loc-470)
  (= (road-length city-loc-19 city-loc-470) 19)
  ; 473,2997 -> 587,2894
  (road city-loc-470 city-loc-300)
  (= (road-length city-loc-470 city-loc-300) 16)
  ; 587,2894 -> 473,2997
  (road city-loc-300 city-loc-470)
  (= (road-length city-loc-300 city-loc-470) 16)
  ; 473,2997 -> 393,2828
  (road city-loc-470 city-loc-328)
  (= (road-length city-loc-470 city-loc-328) 19)
  ; 393,2828 -> 473,2997
  (road city-loc-328 city-loc-470)
  (= (road-length city-loc-328 city-loc-470) 19)
  ; 155,2406 -> 44,2394
  (road city-loc-471 city-loc-212)
  (= (road-length city-loc-471 city-loc-212) 12)
  ; 44,2394 -> 155,2406
  (road city-loc-212 city-loc-471)
  (= (road-length city-loc-212 city-loc-471) 12)
  ; 155,2406 -> 260,2362
  (road city-loc-471 city-loc-214)
  (= (road-length city-loc-471 city-loc-214) 12)
  ; 260,2362 -> 155,2406
  (road city-loc-214 city-loc-471)
  (= (road-length city-loc-214 city-loc-471) 12)
  ; 155,2406 -> 203,2278
  (road city-loc-471 city-loc-259)
  (= (road-length city-loc-471 city-loc-259) 14)
  ; 203,2278 -> 155,2406
  (road city-loc-259 city-loc-471)
  (= (road-length city-loc-259 city-loc-471) 14)
  ; 155,2406 -> 95,2516
  (road city-loc-471 city-loc-327)
  (= (road-length city-loc-471 city-loc-327) 13)
  ; 95,2516 -> 155,2406
  (road city-loc-327 city-loc-471)
  (= (road-length city-loc-327 city-loc-471) 13)
  ; 155,2406 -> 245,2487
  (road city-loc-471 city-loc-466)
  (= (road-length city-loc-471 city-loc-466) 13)
  ; 245,2487 -> 155,2406
  (road city-loc-466 city-loc-471)
  (= (road-length city-loc-466 city-loc-471) 13)
  ; 1251,146 -> 1150,180
  (road city-loc-472 city-loc-120)
  (= (road-length city-loc-472 city-loc-120) 11)
  ; 1150,180 -> 1251,146
  (road city-loc-120 city-loc-472)
  (= (road-length city-loc-120 city-loc-472) 11)
  ; 1251,146 -> 1390,265
  (road city-loc-472 city-loc-322)
  (= (road-length city-loc-472 city-loc-322) 19)
  ; 1390,265 -> 1251,146
  (road city-loc-322 city-loc-472)
  (= (road-length city-loc-322 city-loc-472) 19)
  ; 1251,146 -> 1279,11
  (road city-loc-472 city-loc-447)
  (= (road-length city-loc-472 city-loc-447) 14)
  ; 1279,11 -> 1251,146
  (road city-loc-447 city-loc-472)
  (= (road-length city-loc-447 city-loc-472) 14)
  ; 28,2720 -> 136,2679
  (road city-loc-473 city-loc-71)
  (= (road-length city-loc-473 city-loc-71) 12)
  ; 136,2679 -> 28,2720
  (road city-loc-71 city-loc-473)
  (= (road-length city-loc-71 city-loc-473) 12)
  ; 28,2720 -> 45,2617
  (road city-loc-473 city-loc-321)
  (= (road-length city-loc-473 city-loc-321) 11)
  ; 45,2617 -> 28,2720
  (road city-loc-321 city-loc-473)
  (= (road-length city-loc-321 city-loc-473) 11)
  ; 3196,2563 -> 3263,2654
  (road city-loc-474 city-loc-206)
  (= (road-length city-loc-474 city-loc-206) 12)
  ; 3263,2654 -> 3196,2563
  (road city-loc-206 city-loc-474)
  (= (road-length city-loc-206 city-loc-474) 12)
  ; 3196,2563 -> 3153,2464
  (road city-loc-474 city-loc-336)
  (= (road-length city-loc-474 city-loc-336) 11)
  ; 3153,2464 -> 3196,2563
  (road city-loc-336 city-loc-474)
  (= (road-length city-loc-336 city-loc-474) 11)
  ; 3196,2563 -> 3260,2458
  (road city-loc-474 city-loc-420)
  (= (road-length city-loc-474 city-loc-420) 13)
  ; 3260,2458 -> 3196,2563
  (road city-loc-420 city-loc-474)
  (= (road-length city-loc-420 city-loc-474) 13)
  ; 3196,2563 -> 3162,2660
  (road city-loc-474 city-loc-457)
  (= (road-length city-loc-474 city-loc-457) 11)
  ; 3162,2660 -> 3196,2563
  (road city-loc-457 city-loc-474)
  (= (road-length city-loc-457 city-loc-474) 11)
  ; 610,244 -> 662,98
  (road city-loc-475 city-loc-29)
  (= (road-length city-loc-475 city-loc-29) 16)
  ; 662,98 -> 610,244
  (road city-loc-29 city-loc-475)
  (= (road-length city-loc-29 city-loc-475) 16)
  ; 610,244 -> 509,180
  (road city-loc-475 city-loc-73)
  (= (road-length city-loc-475 city-loc-73) 12)
  ; 509,180 -> 610,244
  (road city-loc-73 city-loc-475)
  (= (road-length city-loc-73 city-loc-475) 12)
  ; 610,244 -> 514,334
  (road city-loc-475 city-loc-133)
  (= (road-length city-loc-475 city-loc-133) 14)
  ; 514,334 -> 610,244
  (road city-loc-133 city-loc-475)
  (= (road-length city-loc-133 city-loc-475) 14)
  ; 610,244 -> 715,247
  (road city-loc-475 city-loc-287)
  (= (road-length city-loc-475 city-loc-287) 11)
  ; 715,247 -> 610,244
  (road city-loc-287 city-loc-475)
  (= (road-length city-loc-287 city-loc-475) 11)
  ; 610,244 -> 583,437
  (road city-loc-475 city-loc-463)
  (= (road-length city-loc-475 city-loc-463) 20)
  ; 583,437 -> 610,244
  (road city-loc-463 city-loc-475)
  (= (road-length city-loc-463 city-loc-475) 20)
  ; 212,1110 -> 134,1214
  (road city-loc-476 city-loc-195)
  (= (road-length city-loc-476 city-loc-195) 13)
  ; 134,1214 -> 212,1110
  (road city-loc-195 city-loc-476)
  (= (road-length city-loc-195 city-loc-476) 13)
  ; 212,1110 -> 101,980
  (road city-loc-476 city-loc-256)
  (= (road-length city-loc-476 city-loc-256) 18)
  ; 101,980 -> 212,1110
  (road city-loc-256 city-loc-476)
  (= (road-length city-loc-256 city-loc-476) 18)
  ; 212,1110 -> 27,1156
  (road city-loc-476 city-loc-364)
  (= (road-length city-loc-476 city-loc-364) 20)
  ; 27,1156 -> 212,1110
  (road city-loc-364 city-loc-476)
  (= (road-length city-loc-364 city-loc-476) 20)
  ; 212,1110 -> 331,1262
  (road city-loc-476 city-loc-408)
  (= (road-length city-loc-476 city-loc-408) 20)
  ; 331,1262 -> 212,1110
  (road city-loc-408 city-loc-476)
  (= (road-length city-loc-408 city-loc-476) 20)
  ; 212,1110 -> 218,1299
  (road city-loc-476 city-loc-445)
  (= (road-length city-loc-476 city-loc-445) 19)
  ; 218,1299 -> 212,1110
  (road city-loc-445 city-loc-476)
  (= (road-length city-loc-445 city-loc-476) 19)
  ; 964,1940 -> 866,1867
  (road city-loc-477 city-loc-21)
  (= (road-length city-loc-477 city-loc-21) 13)
  ; 866,1867 -> 964,1940
  (road city-loc-21 city-loc-477)
  (= (road-length city-loc-21 city-loc-477) 13)
  ; 964,1940 -> 1142,1965
  (road city-loc-477 city-loc-87)
  (= (road-length city-loc-477 city-loc-87) 18)
  ; 1142,1965 -> 964,1940
  (road city-loc-87 city-loc-477)
  (= (road-length city-loc-87 city-loc-477) 18)
  ; 964,1940 -> 960,2062
  (road city-loc-477 city-loc-248)
  (= (road-length city-loc-477 city-loc-248) 13)
  ; 960,2062 -> 964,1940
  (road city-loc-248 city-loc-477)
  (= (road-length city-loc-248 city-loc-477) 13)
  ; 964,1940 -> 1038,1761
  (road city-loc-477 city-loc-456)
  (= (road-length city-loc-477 city-loc-456) 20)
  ; 1038,1761 -> 964,1940
  (road city-loc-456 city-loc-477)
  (= (road-length city-loc-456 city-loc-477) 20)
  ; 1593,1367 -> 1570,1254
  (road city-loc-478 city-loc-54)
  (= (road-length city-loc-478 city-loc-54) 12)
  ; 1570,1254 -> 1593,1367
  (road city-loc-54 city-loc-478)
  (= (road-length city-loc-54 city-loc-478) 12)
  ; 1593,1367 -> 1498,1465
  (road city-loc-478 city-loc-250)
  (= (road-length city-loc-478 city-loc-250) 14)
  ; 1498,1465 -> 1593,1367
  (road city-loc-250 city-loc-478)
  (= (road-length city-loc-250 city-loc-478) 14)
  ; 1593,1367 -> 1726,1298
  (road city-loc-478 city-loc-308)
  (= (road-length city-loc-478 city-loc-308) 15)
  ; 1726,1298 -> 1593,1367
  (road city-loc-308 city-loc-478)
  (= (road-length city-loc-308 city-loc-478) 15)
  ; 1593,1367 -> 1474,1311
  (road city-loc-478 city-loc-423)
  (= (road-length city-loc-478 city-loc-423) 14)
  ; 1474,1311 -> 1593,1367
  (road city-loc-423 city-loc-478)
  (= (road-length city-loc-423 city-loc-478) 14)
  ; 1593,1367 -> 1588,1558
  (road city-loc-478 city-loc-450)
  (= (road-length city-loc-478 city-loc-450) 20)
  ; 1588,1558 -> 1593,1367
  (road city-loc-450 city-loc-478)
  (= (road-length city-loc-450 city-loc-478) 20)
  ; 2808,1958 -> 2898,1839
  (road city-loc-479 city-loc-33)
  (= (road-length city-loc-479 city-loc-33) 15)
  ; 2898,1839 -> 2808,1958
  (road city-loc-33 city-loc-479)
  (= (road-length city-loc-33 city-loc-479) 15)
  ; 2808,1958 -> 2688,1960
  (road city-loc-479 city-loc-43)
  (= (road-length city-loc-479 city-loc-43) 12)
  ; 2688,1960 -> 2808,1958
  (road city-loc-43 city-loc-479)
  (= (road-length city-loc-43 city-loc-479) 12)
  ; 2808,1958 -> 2934,2071
  (road city-loc-479 city-loc-175)
  (= (road-length city-loc-479 city-loc-175) 17)
  ; 2934,2071 -> 2808,1958
  (road city-loc-175 city-loc-479)
  (= (road-length city-loc-175 city-loc-479) 17)
  ; 2808,1958 -> 2793,2060
  (road city-loc-479 city-loc-313)
  (= (road-length city-loc-479 city-loc-313) 11)
  ; 2793,2060 -> 2808,1958
  (road city-loc-313 city-loc-479)
  (= (road-length city-loc-313 city-loc-479) 11)
  ; 143,1805 -> 114,1662
  (road city-loc-480 city-loc-75)
  (= (road-length city-loc-480 city-loc-75) 15)
  ; 114,1662 -> 143,1805
  (road city-loc-75 city-loc-480)
  (= (road-length city-loc-75 city-loc-480) 15)
  ; 143,1805 -> 276,1857
  (road city-loc-480 city-loc-122)
  (= (road-length city-loc-480 city-loc-122) 15)
  ; 276,1857 -> 143,1805
  (road city-loc-122 city-loc-480)
  (= (road-length city-loc-122 city-loc-480) 15)
  ; 143,1805 -> 1,1816
  (road city-loc-480 city-loc-125)
  (= (road-length city-loc-480 city-loc-125) 15)
  ; 1,1816 -> 143,1805
  (road city-loc-125 city-loc-480)
  (= (road-length city-loc-125 city-loc-480) 15)
  ; 143,1805 -> 172,1948
  (road city-loc-480 city-loc-268)
  (= (road-length city-loc-480 city-loc-268) 15)
  ; 172,1948 -> 143,1805
  (road city-loc-268 city-loc-480)
  (= (road-length city-loc-268 city-loc-480) 15)
  ; 143,1805 -> 278,1675
  (road city-loc-480 city-loc-446)
  (= (road-length city-loc-480 city-loc-446) 19)
  ; 278,1675 -> 143,1805
  (road city-loc-446 city-loc-480)
  (= (road-length city-loc-446 city-loc-480) 19)
  (at package-1 city-loc-155)
  (at package-2 city-loc-155)
  (at package-3 city-loc-349)
  (at package-4 city-loc-137)
  (at package-5 city-loc-397)
  (at package-6 city-loc-394)
  (at package-7 city-loc-255)
  (at package-8 city-loc-413)
  (at package-9 city-loc-230)
  (at package-10 city-loc-281)
  (at package-11 city-loc-140)
  (at package-12 city-loc-321)
  (at package-13 city-loc-47)
  (at package-14 city-loc-232)
  (at package-15 city-loc-349)
  (at package-16 city-loc-222)
  (at package-17 city-loc-292)
  (at package-18 city-loc-361)
  (at package-19 city-loc-414)
  (at package-20 city-loc-429)
  (at package-21 city-loc-332)
  (at package-22 city-loc-138)
  (at package-23 city-loc-290)
  (at package-24 city-loc-293)
  (at package-25 city-loc-398)
  (at package-26 city-loc-45)
  (at package-27 city-loc-239)
  (at package-28 city-loc-37)
  (at package-29 city-loc-338)
  (at package-30 city-loc-390)
  (at package-31 city-loc-244)
  (at package-32 city-loc-221)
  (at package-33 city-loc-390)
  (at package-34 city-loc-419)
  (at package-35 city-loc-111)
  (at package-36 city-loc-324)
  (at package-37 city-loc-197)
  (at package-38 city-loc-222)
  (at package-39 city-loc-233)
  (at package-40 city-loc-241)
  (at package-41 city-loc-178)
  (at package-42 city-loc-151)
  (at package-43 city-loc-33)
  (at package-44 city-loc-294)
  (at package-45 city-loc-145)
  (at package-46 city-loc-165)
  (at package-47 city-loc-244)
  (at package-48 city-loc-335)
  (at package-49 city-loc-394)
  (at package-50 city-loc-408)
  (at package-51 city-loc-365)
  (at package-52 city-loc-287)
  (at package-53 city-loc-16)
  (at package-54 city-loc-264)
  (at package-55 city-loc-37)
  (at package-56 city-loc-346)
  (at package-57 city-loc-479)
  (at package-58 city-loc-466)
  (at package-59 city-loc-350)
  (at package-60 city-loc-306)
  (at package-61 city-loc-325)
  (at package-62 city-loc-367)
  (at package-63 city-loc-95)
  (at package-64 city-loc-165)
  (at package-65 city-loc-394)
  (at package-66 city-loc-40)
  (at package-67 city-loc-264)
  (at package-68 city-loc-266)
  (at package-69 city-loc-329)
  (at package-70 city-loc-18)
  (at package-71 city-loc-355)
  (at package-72 city-loc-363)
  (at package-73 city-loc-357)
  (at package-74 city-loc-356)
  (at package-75 city-loc-322)
  (at package-76 city-loc-43)
  (at package-77 city-loc-87)
  (at package-78 city-loc-463)
  (at package-79 city-loc-330)
  (at package-80 city-loc-265)
  (at package-81 city-loc-272)
  (at package-82 city-loc-195)
  (at package-83 city-loc-55)
  (at package-84 city-loc-181)
  (at package-85 city-loc-160)
  (at package-86 city-loc-167)
  (at package-87 city-loc-47)
  (at package-88 city-loc-65)
  (at package-89 city-loc-333)
  (at package-90 city-loc-352)
  (at package-91 city-loc-425)
  (at package-92 city-loc-330)
  (at package-93 city-loc-192)
  (at package-94 city-loc-462)
  (at package-95 city-loc-271)
  (at package-96 city-loc-21)
  (at package-97 city-loc-20)
  (at package-98 city-loc-178)
  (at package-99 city-loc-434)
  (at package-100 city-loc-265)
  (at package-101 city-loc-72)
  (at package-102 city-loc-361)
  (at package-103 city-loc-332)
  (at package-104 city-loc-89)
  (at package-105 city-loc-217)
  (at package-106 city-loc-439)
  (at package-107 city-loc-357)
  (at package-108 city-loc-107)
  (at package-109 city-loc-100)
  (at package-110 city-loc-4)
  (at package-111 city-loc-204)
  (at package-112 city-loc-312)
  (at package-113 city-loc-445)
  (at package-114 city-loc-448)
  (at package-115 city-loc-472)
  (at package-116 city-loc-380)
  (at package-117 city-loc-465)
  (at package-118 city-loc-291)
  (at package-119 city-loc-370)
  (at package-120 city-loc-179)
  (at package-121 city-loc-477)
  (at package-122 city-loc-302)
  (at package-123 city-loc-213)
  (at package-124 city-loc-44)
  (at package-125 city-loc-399)
  (at package-126 city-loc-284)
  (at package-127 city-loc-61)
  (at package-128 city-loc-69)
  (at package-129 city-loc-39)
  (at package-130 city-loc-74)
  (at package-131 city-loc-73)
  (at package-132 city-loc-114)
  (at package-133 city-loc-158)
  (at package-134 city-loc-99)
  (at package-135 city-loc-251)
  (at package-136 city-loc-210)
  (at package-137 city-loc-276)
  (at package-138 city-loc-322)
  (at package-139 city-loc-178)
  (at package-140 city-loc-407)
  (at package-141 city-loc-338)
  (at package-142 city-loc-127)
  (at package-143 city-loc-114)
  (at package-144 city-loc-103)
  (at package-145 city-loc-342)
  (at package-146 city-loc-210)
  (at package-147 city-loc-238)
  (at package-148 city-loc-23)
  (at package-149 city-loc-468)
  (at package-150 city-loc-46)
  (at package-151 city-loc-248)
  (at package-152 city-loc-387)
  (at package-153 city-loc-231)
  (at package-154 city-loc-438)
  (at package-155 city-loc-177)
  (at package-156 city-loc-103)
  (at package-157 city-loc-400)
  (at package-158 city-loc-86)
  (at package-159 city-loc-13)
  (at package-160 city-loc-372)
  (at package-161 city-loc-292)
  (at package-162 city-loc-205)
  (at package-163 city-loc-64)
  (at package-164 city-loc-443)
  (at package-165 city-loc-345)
  (at package-166 city-loc-151)
  (at package-167 city-loc-161)
  (at package-168 city-loc-21)
  (at package-169 city-loc-438)
  (at package-170 city-loc-445)
  (at package-171 city-loc-368)
  (at package-172 city-loc-279)
  (at package-173 city-loc-363)
  (at package-174 city-loc-146)
  (at package-175 city-loc-260)
  (at package-176 city-loc-466)
  (at package-177 city-loc-22)
  (at package-178 city-loc-116)
  (at package-179 city-loc-260)
  (at package-180 city-loc-461)
  (at package-181 city-loc-83)
  (at package-182 city-loc-463)
  (at package-183 city-loc-349)
  (at package-184 city-loc-112)
  (at package-185 city-loc-230)
  (at package-186 city-loc-85)
  (at package-187 city-loc-429)
  (at package-188 city-loc-157)
  (at package-189 city-loc-459)
  (at package-190 city-loc-405)
  (at package-191 city-loc-415)
  (at package-192 city-loc-177)
  (at package-193 city-loc-7)
  (at package-194 city-loc-239)
  (at package-195 city-loc-3)
  (at package-196 city-loc-270)
  (at package-197 city-loc-152)
  (at package-198 city-loc-77)
  (at package-199 city-loc-40)
  (at package-200 city-loc-32)
  (at package-201 city-loc-1)
  (at package-202 city-loc-477)
  (at package-203 city-loc-149)
  (at package-204 city-loc-41)
  (at package-205 city-loc-237)
  (at package-206 city-loc-59)
  (at package-207 city-loc-450)
  (at package-208 city-loc-417)
  (at package-209 city-loc-52)
  (at package-210 city-loc-239)
  (at package-211 city-loc-196)
  (at package-212 city-loc-164)
  (at package-213 city-loc-182)
  (at package-214 city-loc-109)
  (at package-215 city-loc-451)
  (at package-216 city-loc-169)
  (at package-217 city-loc-348)
  (at package-218 city-loc-50)
  (at package-219 city-loc-149)
  (at package-220 city-loc-66)
  (at package-221 city-loc-175)
  (at package-222 city-loc-313)
  (at package-223 city-loc-393)
  (at package-224 city-loc-427)
  (at package-225 city-loc-116)
  (at package-226 city-loc-252)
  (at package-227 city-loc-176)
  (at package-228 city-loc-209)
  (at package-229 city-loc-170)
  (at package-230 city-loc-13)
  (at package-231 city-loc-425)
  (at package-232 city-loc-449)
  (at package-233 city-loc-63)
  (at package-234 city-loc-294)
  (at package-235 city-loc-311)
  (at package-236 city-loc-409)
  (at package-237 city-loc-143)
  (at package-238 city-loc-69)
  (at package-239 city-loc-413)
  (at package-240 city-loc-120)
  (at package-241 city-loc-358)
  (at package-242 city-loc-164)
  (at package-243 city-loc-422)
  (at package-244 city-loc-6)
  (at package-245 city-loc-282)
  (at package-246 city-loc-101)
  (at package-247 city-loc-360)
  (at package-248 city-loc-93)
  (at package-249 city-loc-40)
  (at package-250 city-loc-56)
  (at package-251 city-loc-46)
  (at package-252 city-loc-377)
  (at package-253 city-loc-396)
  (at package-254 city-loc-28)
  (at package-255 city-loc-29)
  (at package-256 city-loc-90)
  (at package-257 city-loc-322)
  (at package-258 city-loc-106)
  (at package-259 city-loc-171)
  (at package-260 city-loc-196)
  (at package-261 city-loc-434)
  (at package-262 city-loc-115)
  (at package-263 city-loc-125)
  (at package-264 city-loc-184)
  (at package-265 city-loc-65)
  (at package-266 city-loc-268)
  (at package-267 city-loc-347)
  (at package-268 city-loc-15)
  (at package-269 city-loc-120)
  (at package-270 city-loc-152)
  (at package-271 city-loc-13)
  (at package-272 city-loc-171)
  (at package-273 city-loc-428)
  (at package-274 city-loc-291)
  (at package-275 city-loc-220)
  (at package-276 city-loc-323)
  (at package-277 city-loc-157)
  (at package-278 city-loc-273)
  (at package-279 city-loc-462)
  (at package-280 city-loc-138)
  (at package-281 city-loc-278)
  (at package-282 city-loc-267)
  (at package-283 city-loc-161)
  (at package-284 city-loc-264)
  (at package-285 city-loc-319)
  (at package-286 city-loc-10)
  (at package-287 city-loc-291)
  (at package-288 city-loc-44)
  (at package-289 city-loc-219)
  (at package-290 city-loc-4)
  (at package-291 city-loc-183)
  (at package-292 city-loc-460)
  (at package-293 city-loc-331)
  (at package-294 city-loc-318)
  (at package-295 city-loc-320)
  (at package-296 city-loc-297)
  (at package-297 city-loc-119)
  (at package-298 city-loc-422)
  (at package-299 city-loc-319)
  (at package-300 city-loc-27)
  (at package-301 city-loc-411)
  (at package-302 city-loc-394)
  (at package-303 city-loc-81)
  (at package-304 city-loc-309)
  (at package-305 city-loc-418)
  (at package-306 city-loc-154)
  (at package-307 city-loc-157)
  (at package-308 city-loc-142)
  (at package-309 city-loc-480)
  (at package-310 city-loc-459)
  (at package-311 city-loc-349)
  (at package-312 city-loc-182)
  (at package-313 city-loc-285)
  (at package-314 city-loc-50)
  (at package-315 city-loc-407)
  (at package-316 city-loc-324)
  (at package-317 city-loc-188)
  (at package-318 city-loc-84)
  (at package-319 city-loc-467)
  (at package-320 city-loc-168)
  (at package-321 city-loc-134)
  (at package-322 city-loc-109)
  (at package-323 city-loc-35)
  (at package-324 city-loc-43)
  (at package-325 city-loc-407)
  (at package-326 city-loc-372)
  (at package-327 city-loc-306)
  (at package-328 city-loc-31)
  (at package-329 city-loc-151)
  (at package-330 city-loc-184)
  (at package-331 city-loc-165)
  (at package-332 city-loc-362)
  (at package-333 city-loc-127)
  (at package-334 city-loc-87)
  (at package-335 city-loc-431)
  (at package-336 city-loc-385)
  (at package-337 city-loc-317)
  (at package-338 city-loc-266)
  (at package-339 city-loc-269)
  (at package-340 city-loc-69)
  (at package-341 city-loc-181)
  (at package-342 city-loc-176)
  (at package-343 city-loc-247)
  (at package-344 city-loc-453)
  (at package-345 city-loc-261)
  (at package-346 city-loc-259)
  (at package-347 city-loc-47)
  (at package-348 city-loc-189)
  (at package-349 city-loc-229)
  (at package-350 city-loc-76)
  (at package-351 city-loc-386)
  (at package-352 city-loc-149)
  (at package-353 city-loc-123)
  (at package-354 city-loc-107)
  (at package-355 city-loc-234)
  (at package-356 city-loc-160)
  (at package-357 city-loc-289)
  (at package-358 city-loc-19)
  (at package-359 city-loc-374)
  (at package-360 city-loc-226)
  (at package-361 city-loc-92)
  (at package-362 city-loc-49)
  (at package-363 city-loc-102)
  (at package-364 city-loc-269)
  (at package-365 city-loc-172)
  (at package-366 city-loc-259)
  (at package-367 city-loc-166)
  (at package-368 city-loc-296)
  (at package-369 city-loc-72)
  (at package-370 city-loc-111)
  (at package-371 city-loc-293)
  (at package-372 city-loc-370)
  (at package-373 city-loc-405)
  (at package-374 city-loc-480)
  (at package-375 city-loc-104)
  (at package-376 city-loc-270)
  (at package-377 city-loc-323)
  (at package-378 city-loc-324)
  (at package-379 city-loc-357)
  (at package-380 city-loc-453)
  (at package-381 city-loc-450)
  (at package-382 city-loc-480)
  (at package-383 city-loc-167)
  (at package-384 city-loc-448)
  (at package-385 city-loc-246)
  (at package-386 city-loc-303)
  (at package-387 city-loc-438)
  (at package-388 city-loc-437)
  (at package-389 city-loc-459)
  (at package-390 city-loc-129)
  (at package-391 city-loc-465)
  (at package-392 city-loc-292)
  (at package-393 city-loc-65)
  (at package-394 city-loc-213)
  (at package-395 city-loc-235)
  (at package-396 city-loc-149)
  (at package-397 city-loc-221)
  (at package-398 city-loc-146)
  (at package-399 city-loc-141)
  (at package-400 city-loc-47)
  (at package-401 city-loc-354)
  (at package-402 city-loc-89)
  (at package-403 city-loc-67)
  (at package-404 city-loc-31)
  (at package-405 city-loc-411)
  (at package-406 city-loc-399)
  (at package-407 city-loc-193)
  (at package-408 city-loc-480)
  (at package-409 city-loc-383)
  (at package-410 city-loc-356)
  (at package-411 city-loc-137)
  (at package-412 city-loc-142)
  (at package-413 city-loc-417)
  (at package-414 city-loc-373)
  (at package-415 city-loc-246)
  (at package-416 city-loc-150)
  (at package-417 city-loc-69)
  (at package-418 city-loc-51)
  (at package-419 city-loc-49)
  (at package-420 city-loc-16)
  (at package-421 city-loc-22)
  (at package-422 city-loc-369)
  (at package-423 city-loc-365)
  (at package-424 city-loc-208)
  (at package-425 city-loc-195)
  (at package-426 city-loc-313)
  (at package-427 city-loc-296)
  (at package-428 city-loc-119)
  (at package-429 city-loc-126)
  (at package-430 city-loc-378)
  (at package-431 city-loc-400)
  (at package-432 city-loc-378)
  (at package-433 city-loc-371)
  (at package-434 city-loc-303)
  (at package-435 city-loc-354)
  (at package-436 city-loc-390)
  (at package-437 city-loc-299)
  (at package-438 city-loc-309)
  (at package-439 city-loc-399)
  (at package-440 city-loc-417)
  (at package-441 city-loc-437)
  (at package-442 city-loc-229)
  (at package-443 city-loc-246)
  (at package-444 city-loc-321)
  (at package-445 city-loc-473)
  (at package-446 city-loc-22)
  (at package-447 city-loc-111)
  (at package-448 city-loc-372)
  (at package-449 city-loc-162)
  (at package-450 city-loc-237)
  (at package-451 city-loc-401)
  (at package-452 city-loc-275)
  (at package-453 city-loc-133)
  (at package-454 city-loc-200)
  (at package-455 city-loc-351)
  (at package-456 city-loc-162)
  (at package-457 city-loc-259)
  (at package-458 city-loc-79)
  (at package-459 city-loc-16)
  (at package-460 city-loc-46)
  (at package-461 city-loc-57)
  (at package-462 city-loc-266)
  (at package-463 city-loc-217)
  (at package-464 city-loc-282)
  (at package-465 city-loc-218)
  (at package-466 city-loc-204)
  (at package-467 city-loc-385)
  (at package-468 city-loc-336)
  (at package-469 city-loc-48)
  (at package-470 city-loc-294)
  (at package-471 city-loc-250)
  (at package-472 city-loc-275)
  (at package-473 city-loc-456)
  (at package-474 city-loc-399)
  (at package-475 city-loc-4)
  (at package-476 city-loc-330)
  (at package-477 city-loc-202)
  (at package-478 city-loc-276)
  (at package-479 city-loc-151)
  (at package-480 city-loc-11)
  (at truck-1 city-loc-173)
  (capacity truck-1 capacity-3)
  (at truck-2 city-loc-110)
  (capacity truck-2 capacity-3)
  (at truck-3 city-loc-231)
  (capacity truck-3 capacity-4)
  (at truck-4 city-loc-90)
  (capacity truck-4 capacity-3)
  (at truck-5 city-loc-193)
  (capacity truck-5 capacity-2)
  (at truck-6 city-loc-398)
  (capacity truck-6 capacity-3)
  (at truck-7 city-loc-382)
  (capacity truck-7 capacity-3)
  (at truck-8 city-loc-77)
  (capacity truck-8 capacity-4)
  (at truck-9 city-loc-357)
  (capacity truck-9 capacity-3)
  (at truck-10 city-loc-68)
  (capacity truck-10 capacity-4)
  (at truck-11 city-loc-333)
  (capacity truck-11 capacity-3)
  (at truck-12 city-loc-446)
  (capacity truck-12 capacity-4)
  (at truck-13 city-loc-84)
  (capacity truck-13 capacity-2)
  (at truck-14 city-loc-224)
  (capacity truck-14 capacity-4)
  (at truck-15 city-loc-50)
  (capacity truck-15 capacity-2)
  (at truck-16 city-loc-363)
  (capacity truck-16 capacity-4)
  (at truck-17 city-loc-113)
  (capacity truck-17 capacity-4)
  (at truck-18 city-loc-14)
  (capacity truck-18 capacity-4)
  (at truck-19 city-loc-110)
  (capacity truck-19 capacity-4)
  (at truck-20 city-loc-218)
  (capacity truck-20 capacity-4)
  (at truck-21 city-loc-116)
  (capacity truck-21 capacity-4)
  (at truck-22 city-loc-83)
  (capacity truck-22 capacity-2)
  (at truck-23 city-loc-437)
  (capacity truck-23 capacity-2)
  (at truck-24 city-loc-455)
  (capacity truck-24 capacity-4)
  (at truck-25 city-loc-176)
  (capacity truck-25 capacity-4)
  (at truck-26 city-loc-78)
  (capacity truck-26 capacity-3)
 )
 (:goal (and
  (at package-1 city-loc-304)
  (at package-2 city-loc-31)
  (at package-3 city-loc-194)
  (at package-4 city-loc-468)
  (at package-5 city-loc-171)
  (at package-6 city-loc-360)
  (at package-7 city-loc-248)
  (at package-8 city-loc-199)
  (at package-9 city-loc-414)
  (at package-10 city-loc-346)
  (at package-11 city-loc-346)
  (at package-12 city-loc-270)
  (at package-13 city-loc-122)
  (at package-14 city-loc-146)
  (at package-15 city-loc-304)
  (at package-16 city-loc-440)
  (at package-17 city-loc-251)
  (at package-18 city-loc-393)
  (at package-19 city-loc-247)
  (at package-20 city-loc-310)
  (at package-21 city-loc-81)
  (at package-22 city-loc-25)
  (at package-23 city-loc-239)
  (at package-24 city-loc-264)
  (at package-25 city-loc-80)
  (at package-26 city-loc-70)
  (at package-27 city-loc-390)
  (at package-28 city-loc-419)
  (at package-29 city-loc-283)
  (at package-30 city-loc-95)
  (at package-31 city-loc-215)
  (at package-32 city-loc-137)
  (at package-33 city-loc-363)
  (at package-34 city-loc-185)
  (at package-35 city-loc-430)
  (at package-36 city-loc-26)
  (at package-37 city-loc-436)
  (at package-38 city-loc-286)
  (at package-39 city-loc-192)
  (at package-40 city-loc-470)
  (at package-41 city-loc-416)
  (at package-42 city-loc-445)
  (at package-43 city-loc-181)
  (at package-44 city-loc-397)
  (at package-45 city-loc-352)
  (at package-46 city-loc-480)
  (at package-47 city-loc-45)
  (at package-48 city-loc-50)
  (at package-49 city-loc-395)
  (at package-50 city-loc-238)
  (at package-51 city-loc-356)
  (at package-52 city-loc-197)
  (at package-53 city-loc-404)
  (at package-54 city-loc-329)
  (at package-55 city-loc-4)
  (at package-56 city-loc-468)
  (at package-57 city-loc-466)
  (at package-58 city-loc-157)
  (at package-59 city-loc-262)
  (at package-60 city-loc-345)
  (at package-61 city-loc-238)
  (at package-62 city-loc-304)
  (at package-63 city-loc-60)
  (at package-64 city-loc-42)
  (at package-65 city-loc-156)
  (at package-66 city-loc-42)
  (at package-67 city-loc-140)
  (at package-68 city-loc-258)
  (at package-69 city-loc-168)
  (at package-70 city-loc-170)
  (at package-71 city-loc-83)
  (at package-72 city-loc-215)
  (at package-73 city-loc-24)
  (at package-74 city-loc-391)
  (at package-75 city-loc-45)
  (at package-76 city-loc-299)
  (at package-77 city-loc-126)
  (at package-78 city-loc-3)
  (at package-79 city-loc-436)
  (at package-80 city-loc-420)
  (at package-81 city-loc-122)
  (at package-82 city-loc-67)
  (at package-83 city-loc-305)
  (at package-84 city-loc-455)
  (at package-85 city-loc-194)
  (at package-86 city-loc-196)
  (at package-87 city-loc-165)
  (at package-88 city-loc-257)
  (at package-89 city-loc-239)
  (at package-90 city-loc-250)
  (at package-91 city-loc-96)
  (at package-92 city-loc-59)
  (at package-93 city-loc-225)
  (at package-94 city-loc-146)
  (at package-95 city-loc-460)
  (at package-96 city-loc-420)
  (at package-97 city-loc-130)
  (at package-98 city-loc-33)
  (at package-99 city-loc-386)
  (at package-100 city-loc-480)
  (at package-101 city-loc-287)
  (at package-102 city-loc-313)
  (at package-103 city-loc-374)
  (at package-104 city-loc-159)
  (at package-105 city-loc-226)
  (at package-106 city-loc-468)
  (at package-107 city-loc-175)
  (at package-108 city-loc-78)
  (at package-109 city-loc-213)
  (at package-110 city-loc-195)
  (at package-111 city-loc-414)
  (at package-112 city-loc-308)
  (at package-113 city-loc-118)
  (at package-114 city-loc-317)
  (at package-115 city-loc-419)
  (at package-116 city-loc-23)
  (at package-117 city-loc-370)
  (at package-118 city-loc-469)
  (at package-119 city-loc-75)
  (at package-120 city-loc-136)
  (at package-121 city-loc-247)
  (at package-122 city-loc-15)
  (at package-123 city-loc-7)
  (at package-124 city-loc-147)
  (at package-125 city-loc-295)
  (at package-126 city-loc-173)
  (at package-127 city-loc-94)
  (at package-128 city-loc-469)
  (at package-129 city-loc-345)
  (at package-130 city-loc-422)
  (at package-131 city-loc-131)
  (at package-132 city-loc-1)
  (at package-133 city-loc-73)
  (at package-134 city-loc-309)
  (at package-135 city-loc-189)
  (at package-136 city-loc-348)
  (at package-137 city-loc-474)
  (at package-138 city-loc-412)
  (at package-139 city-loc-74)
  (at package-140 city-loc-274)
  (at package-141 city-loc-331)
  (at package-142 city-loc-122)
  (at package-143 city-loc-303)
  (at package-144 city-loc-368)
  (at package-145 city-loc-173)
  (at package-146 city-loc-188)
  (at package-147 city-loc-179)
  (at package-148 city-loc-100)
  (at package-149 city-loc-189)
  (at package-150 city-loc-387)
  (at package-151 city-loc-329)
  (at package-152 city-loc-343)
  (at package-153 city-loc-101)
  (at package-154 city-loc-244)
  (at package-155 city-loc-301)
  (at package-156 city-loc-73)
  (at package-157 city-loc-40)
  (at package-158 city-loc-60)
  (at package-159 city-loc-329)
  (at package-160 city-loc-100)
  (at package-161 city-loc-48)
  (at package-162 city-loc-30)
  (at package-163 city-loc-426)
  (at package-164 city-loc-425)
  (at package-165 city-loc-224)
  (at package-166 city-loc-335)
  (at package-167 city-loc-345)
  (at package-168 city-loc-336)
  (at package-169 city-loc-62)
  (at package-170 city-loc-420)
  (at package-171 city-loc-346)
  (at package-172 city-loc-360)
  (at package-173 city-loc-269)
  (at package-174 city-loc-108)
  (at package-175 city-loc-473)
  (at package-176 city-loc-196)
  (at package-177 city-loc-419)
  (at package-178 city-loc-362)
  (at package-179 city-loc-411)
  (at package-180 city-loc-383)
  (at package-181 city-loc-217)
  (at package-182 city-loc-196)
  (at package-183 city-loc-165)
  (at package-184 city-loc-100)
  (at package-185 city-loc-177)
  (at package-186 city-loc-129)
  (at package-187 city-loc-440)
  (at package-188 city-loc-211)
  (at package-189 city-loc-87)
  (at package-190 city-loc-382)
  (at package-191 city-loc-463)
  (at package-192 city-loc-333)
  (at package-193 city-loc-468)
  (at package-194 city-loc-46)
  (at package-195 city-loc-143)
  (at package-196 city-loc-387)
  (at package-197 city-loc-75)
  (at package-198 city-loc-291)
  (at package-199 city-loc-386)
  (at package-200 city-loc-127)
  (at package-201 city-loc-303)
  (at package-202 city-loc-373)
  (at package-203 city-loc-73)
  (at package-204 city-loc-96)
  (at package-205 city-loc-219)
  (at package-206 city-loc-440)
  (at package-207 city-loc-273)
  (at package-208 city-loc-334)
  (at package-209 city-loc-131)
  (at package-210 city-loc-356)
  (at package-211 city-loc-448)
  (at package-212 city-loc-231)
  (at package-213 city-loc-368)
  (at package-214 city-loc-41)
  (at package-215 city-loc-72)
  (at package-216 city-loc-405)
  (at package-217 city-loc-154)
  (at package-218 city-loc-249)
  (at package-219 city-loc-361)
  (at package-220 city-loc-181)
  (at package-221 city-loc-232)
  (at package-222 city-loc-390)
  (at package-223 city-loc-236)
  (at package-224 city-loc-60)
  (at package-225 city-loc-416)
  (at package-226 city-loc-231)
  (at package-227 city-loc-475)
  (at package-228 city-loc-83)
  (at package-229 city-loc-341)
  (at package-230 city-loc-117)
  (at package-231 city-loc-421)
  (at package-232 city-loc-61)
  (at package-233 city-loc-22)
  (at package-234 city-loc-359)
  (at package-235 city-loc-177)
  (at package-236 city-loc-423)
  (at package-237 city-loc-409)
  (at package-238 city-loc-210)
  (at package-239 city-loc-459)
  (at package-240 city-loc-205)
  (at package-241 city-loc-362)
  (at package-242 city-loc-327)
  (at package-243 city-loc-269)
  (at package-244 city-loc-167)
  (at package-245 city-loc-262)
  (at package-246 city-loc-87)
  (at package-247 city-loc-426)
  (at package-248 city-loc-315)
  (at package-249 city-loc-444)
  (at package-250 city-loc-269)
  (at package-251 city-loc-196)
  (at package-252 city-loc-36)
  (at package-253 city-loc-410)
  (at package-254 city-loc-134)
  (at package-255 city-loc-358)
  (at package-256 city-loc-112)
  (at package-257 city-loc-36)
  (at package-258 city-loc-334)
  (at package-259 city-loc-399)
  (at package-260 city-loc-108)
  (at package-261 city-loc-208)
  (at package-262 city-loc-134)
  (at package-263 city-loc-297)
  (at package-264 city-loc-127)
  (at package-265 city-loc-167)
  (at package-266 city-loc-307)
  (at package-267 city-loc-420)
  (at package-268 city-loc-336)
  (at package-269 city-loc-119)
  (at package-270 city-loc-12)
  (at package-271 city-loc-333)
  (at package-272 city-loc-285)
  (at package-273 city-loc-262)
  (at package-274 city-loc-301)
  (at package-275 city-loc-47)
  (at package-276 city-loc-273)
  (at package-277 city-loc-396)
  (at package-278 city-loc-236)
  (at package-279 city-loc-80)
  (at package-280 city-loc-329)
  (at package-281 city-loc-436)
  (at package-282 city-loc-377)
  (at package-283 city-loc-21)
  (at package-284 city-loc-26)
  (at package-285 city-loc-291)
  (at package-286 city-loc-25)
  (at package-287 city-loc-162)
  (at package-288 city-loc-136)
  (at package-289 city-loc-442)
  (at package-290 city-loc-345)
  (at package-291 city-loc-45)
  (at package-292 city-loc-456)
  (at package-293 city-loc-13)
  (at package-294 city-loc-246)
  (at package-295 city-loc-19)
  (at package-296 city-loc-356)
  (at package-297 city-loc-49)
  (at package-298 city-loc-22)
  (at package-299 city-loc-224)
  (at package-300 city-loc-332)
  (at package-301 city-loc-239)
  (at package-302 city-loc-76)
  (at package-303 city-loc-336)
  (at package-304 city-loc-156)
  (at package-305 city-loc-424)
  (at package-306 city-loc-459)
  (at package-307 city-loc-26)
  (at package-308 city-loc-19)
  (at package-309 city-loc-443)
  (at package-310 city-loc-53)
  (at package-311 city-loc-16)
  (at package-312 city-loc-376)
  (at package-313 city-loc-176)
  (at package-314 city-loc-166)
  (at package-315 city-loc-46)
  (at package-316 city-loc-117)
  (at package-317 city-loc-428)
  (at package-318 city-loc-289)
  (at package-319 city-loc-6)
  (at package-320 city-loc-207)
  (at package-321 city-loc-439)
  (at package-322 city-loc-20)
  (at package-323 city-loc-392)
  (at package-324 city-loc-272)
  (at package-325 city-loc-259)
  (at package-326 city-loc-97)
  (at package-327 city-loc-238)
  (at package-328 city-loc-244)
  (at package-329 city-loc-98)
  (at package-330 city-loc-77)
  (at package-331 city-loc-6)
  (at package-332 city-loc-342)
  (at package-333 city-loc-252)
  (at package-334 city-loc-165)
  (at package-335 city-loc-242)
  (at package-336 city-loc-108)
  (at package-337 city-loc-111)
  (at package-338 city-loc-65)
  (at package-339 city-loc-382)
  (at package-340 city-loc-110)
  (at package-341 city-loc-308)
  (at package-342 city-loc-60)
  (at package-343 city-loc-449)
  (at package-344 city-loc-93)
  (at package-345 city-loc-361)
  (at package-346 city-loc-429)
  (at package-347 city-loc-296)
  (at package-348 city-loc-109)
  (at package-349 city-loc-239)
  (at package-350 city-loc-102)
  (at package-351 city-loc-55)
  (at package-352 city-loc-456)
  (at package-353 city-loc-283)
  (at package-354 city-loc-102)
  (at package-355 city-loc-312)
  (at package-356 city-loc-332)
  (at package-357 city-loc-450)
  (at package-358 city-loc-325)
  (at package-359 city-loc-462)
  (at package-360 city-loc-432)
  (at package-361 city-loc-37)
  (at package-362 city-loc-78)
  (at package-363 city-loc-127)
  (at package-364 city-loc-39)
  (at package-365 city-loc-160)
  (at package-366 city-loc-3)
  (at package-367 city-loc-128)
  (at package-368 city-loc-282)
  (at package-369 city-loc-129)
  (at package-370 city-loc-417)
  (at package-371 city-loc-374)
  (at package-372 city-loc-347)
  (at package-373 city-loc-372)
  (at package-374 city-loc-122)
  (at package-375 city-loc-92)
  (at package-376 city-loc-59)
  (at package-377 city-loc-286)
  (at package-378 city-loc-75)
  (at package-379 city-loc-175)
  (at package-380 city-loc-112)
  (at package-381 city-loc-441)
  (at package-382 city-loc-11)
  (at package-383 city-loc-116)
  (at package-384 city-loc-207)
  (at package-385 city-loc-234)
  (at package-386 city-loc-339)
  (at package-387 city-loc-416)
  (at package-388 city-loc-75)
  (at package-389 city-loc-205)
  (at package-390 city-loc-120)
  (at package-391 city-loc-56)
  (at package-392 city-loc-445)
  (at package-393 city-loc-213)
  (at package-394 city-loc-146)
  (at package-395 city-loc-302)
  (at package-396 city-loc-408)
  (at package-397 city-loc-199)
  (at package-398 city-loc-446)
  (at package-399 city-loc-258)
  (at package-400 city-loc-418)
  (at package-401 city-loc-179)
  (at package-402 city-loc-325)
  (at package-403 city-loc-85)
  (at package-404 city-loc-353)
  (at package-405 city-loc-413)
  (at package-406 city-loc-338)
  (at package-407 city-loc-140)
  (at package-408 city-loc-240)
  (at package-409 city-loc-388)
  (at package-410 city-loc-475)
  (at package-411 city-loc-114)
  (at package-412 city-loc-329)
  (at package-413 city-loc-232)
  (at package-414 city-loc-18)
  (at package-415 city-loc-232)
  (at package-416 city-loc-92)
  (at package-417 city-loc-292)
  (at package-418 city-loc-66)
  (at package-419 city-loc-39)
  (at package-420 city-loc-61)
  (at package-421 city-loc-243)
  (at package-422 city-loc-187)
  (at package-423 city-loc-174)
  (at package-424 city-loc-131)
  (at package-425 city-loc-360)
  (at package-426 city-loc-189)
  (at package-427 city-loc-252)
  (at package-428 city-loc-385)
  (at package-429 city-loc-435)
  (at package-430 city-loc-372)
  (at package-431 city-loc-451)
  (at package-432 city-loc-419)
  (at package-433 city-loc-406)
  (at package-434 city-loc-297)
  (at package-435 city-loc-203)
  (at package-436 city-loc-5)
  (at package-437 city-loc-260)
  (at package-438 city-loc-273)
  (at package-439 city-loc-213)
  (at package-440 city-loc-400)
  (at package-441 city-loc-396)
  (at package-442 city-loc-86)
  (at package-443 city-loc-396)
  (at package-444 city-loc-67)
  (at package-445 city-loc-154)
  (at package-446 city-loc-416)
  (at package-447 city-loc-1)
  (at package-448 city-loc-404)
  (at package-449 city-loc-211)
  (at package-450 city-loc-470)
  (at package-451 city-loc-316)
  (at package-452 city-loc-286)
  (at package-453 city-loc-430)
  (at package-454 city-loc-1)
  (at package-455 city-loc-158)
  (at package-456 city-loc-407)
  (at package-457 city-loc-93)
  (at package-458 city-loc-22)
  (at package-459 city-loc-65)
  (at package-460 city-loc-56)
  (at package-461 city-loc-464)
  (at package-462 city-loc-383)
  (at package-463 city-loc-327)
  (at package-464 city-loc-274)
  (at package-465 city-loc-113)
  (at package-466 city-loc-462)
  (at package-467 city-loc-138)
  (at package-468 city-loc-127)
  (at package-469 city-loc-190)
  (at package-470 city-loc-163)
  (at package-471 city-loc-224)
  (at package-472 city-loc-326)
  (at package-473 city-loc-232)
  (at package-474 city-loc-280)
  (at package-475 city-loc-163)
  (at package-476 city-loc-147)
  (at package-477 city-loc-126)
  (at package-478 city-loc-130)
  (at package-479 city-loc-438)
  (at package-480 city-loc-180)
 ))
 (:metric minimize (total-cost))
)
