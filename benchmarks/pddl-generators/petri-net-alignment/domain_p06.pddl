(define (domain petri-net-alignment)
(:requirements :action-costs :typing :equality)
(:types
    place event
)
(:constants
    t957 - place
    t961 - place
    t969 - place
    t955 - place
    t949 - place
    t958 - place
    t960 - place
    t972 - place
    t956 - place
    t959 - place
    t964 - place
    t973 - place
    t952 - place
    t954 - place
    t971 - place
    t970 - place
    t923 - place
    t968 - place
    t967 - place
    t953 - place
    t924 - place
    t965 - place
    t951 - place
    t962 - place
    t963 - place
    t966 - place
    t974 - place
    ev1 - event
    ev2 - event
    ev3 - event
    ev4 - event
    ev5 - event
    ev6 - event
    ev7 - event
    ev8 - event
    ev9 - event
    ev10 - event
    ev11 - event
    ev12 - event
    ev13 - event
    ev14 - event
    ev15 - event
    ev16 - event
    ev17 - event
    ev18 - event
    ev19 - event
    ev20 - event
    ev21 - event
    ev22 - event
    ev23 - event
    ev24 - event
    ev25 - event
    ev26 - event
    ev27 - event
    ev28 - event
    ev29 - event
    ev30 - event
    ev31 - event
    ev32 - event
    ev33 - event
    ev34 - event
    ev35 - event
    ev36 - event
    ev37 - event
    ev38 - event
    ev39 - event
    ev40 - event
    ev41 - event
    ev42 - event
    ev43 - event
    ev44 - event
    ev45 - event
    ev46 - event
    ev47 - event
    ev48 - event
    ev49 - event
    ev50 - event
    ev51 - event
    ev52 - event
    ev53 - event
    ev54 - event
    ev55 - event
    ev56 - event
    ev57 - event
    ev58 - event
    ev59 - event
    ev60 - event
    ev61 - event
    ev62 - event
    ev63 - event
    ev64 - event
    ev65 - event
    ev66 - event
    ev67 - event
    ev68 - event
    ev69 - event
    ev70 - event
    ev71 - event
    ev72 - event
    ev73 - event
    ev74 - event
    ev75 - event
    ev76 - event
    ev77 - event
    ev78 - event
    ev79 - event
    ev80 - event
    ev81 - event
    ev82 - event
    ev83 - event
    ev84 - event
    ev85 - event
    ev86 - event
    ev87 - event
    ev88 - event
    ev89 - event
    ev90 - event
    ev91 - event
    ev92 - event
    ev93 - event
    ev94 - event
    ev95 - event
    ev96 - event
    ev97 - event
    ev98 - event
    ev99 - event
    ev100 - event
    ev101 - event
    ev102 - event
    ev103 - event
    ev104 - event
    ev105 - event
    ev106 - event
    ev107 - event
    ev108 - event
    ev109 - event
    ev110 - event
    ev111 - event
    ev112 - event
    ev113 - event
    ev114 - event
    ev115 - event
    ev116 - event
    ev117 - event
    ev118 - event
    ev119 - event
    ev120 - event
    ev121 - event
    ev122 - event
    ev123 - event
    ev124 - event
    ev125 - event
    ev126 - event
    ev127 - event
    ev128 - event
    ev129 - event
    ev130 - event
    ev131 - event
    ev132 - event
    ev133 - event
    ev134 - event
    ev135 - event
    ev136 - event
    ev137 - event
    ev138 - event
    ev139 - event
    ev140 - event
    ev141 - event
    ev142 - event
    ev143 - event
    ev144 - event
    ev145 - event
    ev146 - event
    ev147 - event
    ev148 - event
    ev149 - event
    ev150 - event
    ev151 - event
    ev152 - event
    ev153 - event
    ev154 - event
    ev155 - event
    ev156 - event
    ev157 - event
    ev158 - event
    ev159 - event
    ev160 - event
    ev161 - event
    ev162 - event
    ev163 - event
    ev164 - event
    ev165 - event
    ev166 - event
    ev167 - event
    ev168 - event
    ev169 - event
    ev170 - event
    ev171 - event
    ev172 - event
    ev173 - event
    ev174 - event
    ev175 - event
    ev176 - event
    ev177 - event
    ev178 - event
    ev179 - event
    ev180 - event
    ev181 - event
    ev182 - event
    ev183 - event
    ev184 - event
    ev185 - event
    ev186 - event
    ev187 - event
    ev188 - event
    ev189 - event
    ev190 - event
    ev191 - event
    ev192 - event
    ev193 - event
    ev194 - event
    ev195 - event
    ev196 - event
    ev197 - event
    ev198 - event
    ev199 - event
    ev200 - event
    ev201 - event
    ev202 - event
    ev203 - event
    ev204 - event
    ev205 - event
    ev206 - event
    ev207 - event
    ev208 - event
    ev209 - event
    ev210 - event
    ev211 - event
    ev212 - event
    ev213 - event
    ev214 - event
    ev215 - event
    ev216 - event
    ev217 - event
    ev218 - event
    ev219 - event
    ev220 - event
    ev221 - event
    ev222 - event
    ev223 - event
    ev224 - event
    ev225 - event
    ev226 - event
    ev227 - event
    ev228 - event
    ev229 - event
    ev230 - event
    ev231 - event
    ev232 - event
    ev233 - event
    ev234 - event
    ev235 - event
    ev236 - event
    ev237 - event
    ev238 - event
    ev239 - event
    ev240 - event
    ev241 - event
    ev242 - event
    ev243 - event
    ev244 - event
    ev245 - event
    ev246 - event
    ev247 - event
    ev248 - event
    ev249 - event
    ev250 - event
    ev251 - event
    ev252 - event
    ev253 - event
    ev254 - event
    ev255 - event
    ev256 - event
    ev257 - event
    ev258 - event
    ev259 - event
    ev260 - event
    ev261 - event
    ev262 - event
    ev263 - event
    ev264 - event
    ev265 - event
    ev266 - event
    ev267 - event
    ev268 - event
    ev269 - event
    ev270 - event
    ev271 - event
    ev272 - event
    ev273 - event
    ev274 - event
    ev275 - event
    ev276 - event
    ev277 - event
    ev278 - event
    ev279 - event
    ev280 - event
    ev281 - event
    ev282 - event
    ev283 - event
    ev284 - event
    ev285 - event
    ev286 - event
    ev287 - event
    ev288 - event
    ev289 - event
    ev290 - event
    ev291 - event
    ev292 - event
    ev293 - event
    ev294 - event
    ev295 - event
    ev296 - event
    ev297 - event
    ev298 - event
    ev299 - event
    ev300 - event
    ev301 - event
    ev302 - event
    ev303 - event
    ev304 - event
    ev305 - event
    ev306 - event
    ev307 - event
    ev308 - event
    ev309 - event
    ev310 - event
    ev311 - event
    ev312 - event
    ev313 - event
    ev314 - event
    ev315 - event
    ev316 - event
    ev317 - event
    ev318 - event
    ev319 - event
    ev320 - event
    ev321 - event
    ev322 - event
    ev323 - event
    ev324 - event
    ev325 - event
    ev326 - event
    ev327 - event
    ev328 - event
    ev329 - event
    ev330 - event
    ev331 - event
    ev332 - event
    ev333 - event
    ev334 - event
    ev335 - event
    ev336 - event
    ev337 - event
    ev338 - event
    ev339 - event
    ev340 - event
    ev341 - event
    ev342 - event
    ev343 - event
    ev344 - event
    ev345 - event
    ev346 - event
    ev347 - event
    ev348 - event
    ev349 - event
    ev350 - event
    ev351 - event
    ev352 - event
    ev353 - event
    ev354 - event
    ev355 - event
    ev356 - event
    ev357 - event
    ev358 - event
    ev359 - event
    ev360 - event
    ev361 - event
    ev362 - event
    ev363 - event
    ev364 - event
    ev365 - event
    ev366 - event
    ev367 - event
    ev368 - event
    ev369 - event
    ev370 - event
    ev371 - event
    ev372 - event
    ev373 - event
    ev374 - event
    ev375 - event
    ev376 - event
    ev377 - event
    ev378 - event
    ev379 - event
    ev380 - event
    ev381 - event
    ev382 - event
    ev383 - event
    ev384 - event
    ev385 - event
    ev386 - event
    ev387 - event
    ev388 - event
    ev389 - event
    ev390 - event
    ev391 - event
    ev392 - event
    ev393 - event
    ev394 - event
    ev395 - event
    ev396 - event
    ev397 - event
    ev398 - event
    ev399 - event
    ev400 - event
    ev401 - event
    ev402 - event
    ev403 - event
    ev404 - event
    ev405 - event
    ev406 - event
    ev407 - event
    ev408 - event
    ev409 - event
    ev410 - event
    ev411 - event
    ev412 - event
    ev413 - event
    ev414 - event
    ev415 - event
    ev416 - event
    ev417 - event
    ev418 - event
    ev419 - event
    ev420 - event
    ev421 - event
    ev422 - event
    ev423 - event
    ev424 - event
    ev425 - event
    ev426 - event
    ev427 - event
    ev428 - event
    ev429 - event
    ev430 - event
    ev431 - event
    ev432 - event
    ev433 - event
    ev434 - event
    ev435 - event
    ev436 - event
    ev437 - event
    ev438 - event
    ev439 - event
    ev440 - event
    ev441 - event
    ev442 - event
    ev443 - event
    ev444 - event
    ev445 - event
    ev446 - event
    ev447 - event
    ev448 - event
    ev449 - event
    ev450 - event
    ev451 - event
    ev452 - event
    ev453 - event
    ev454 - event
    ev455 - event
    ev456 - event
    ev457 - event
    ev458 - event
    ev459 - event
    ev460 - event
    ev461 - event
    ev462 - event
    ev463 - event
    ev464 - event
    ev465 - event
    ev466 - event
    ev467 - event
    ev468 - event
    ev469 - event
    ev470 - event
    ev471 - event
    ev472 - event
    ev473 - event
    ev474 - event
    ev475 - event
    ev476 - event
    ev477 - event
    ev478 - event
    ev479 - event
    ev480 - event
    ev481 - event
    ev482 - event
    ev483 - event
    ev484 - event
    ev485 - event
    ev486 - event
    ev487 - event
    ev488 - event
    ev489 - event
    ev490 - event
    ev491 - event
    ev492 - event
    ev493 - event
    ev494 - event
    ev495 - event
    ev496 - event
    ev497 - event
    ev498 - event
    ev499 - event
    ev500 - event
    ev501 - event
    ev502 - event
    ev503 - event
    ev504 - event
    ev505 - event
    ev506 - event
    ev507 - event
    ev508 - event
    ev509 - event
    ev510 - event
    ev511 - event
    ev512 - event
    ev513 - event
    ev514 - event
    ev515 - event
    ev516 - event
    ev517 - event
    ev518 - event
    ev519 - event
    ev520 - event
    ev521 - event
    ev522 - event
    ev523 - event
    ev524 - event
    ev525 - event
    ev526 - event
    ev527 - event
    ev528 - event
    ev529 - event
    ev530 - event
    ev531 - event
    ev532 - event
    ev533 - event
    ev534 - event
    ev535 - event
    ev536 - event
    ev537 - event
    ev538 - event
    ev539 - event
    ev540 - event
    ev541 - event
    ev542 - event
    ev543 - event
    ev544 - event
    ev545 - event
    ev546 - event
    ev547 - event
    ev548 - event
    ev549 - event
    ev550 - event
    ev551 - event
    ev552 - event
    ev553 - event
    ev554 - event
    ev555 - event
    ev556 - event
    ev557 - event
    ev558 - event
    ev559 - event
    ev560 - event
    ev561 - event
    ev562 - event
    ev563 - event
    ev564 - event
    ev565 - event
    ev566 - event
    ev567 - event
    ev568 - event
    ev569 - event
    ev570 - event
    evend - event
)
(:predicates
    (token ?p - place)
    (tracepointer ?e - event)
    (allowed)
)
(:functions
    (total-cost) - number
)
(:action movesync-activityo-ev45
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev45)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev45))
        (tracepointer ev46)
    )
)

(:action movesync-activityo-ev46
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev46)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev46))
        (tracepointer ev47)
    )
)

(:action movesync-activityo-ev68
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev68)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev68))
        (tracepointer ev69)
    )
)

(:action movesync-activityo-ev131
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev131)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev131))
        (tracepointer ev132)
    )
)

(:action movesync-activityo-ev138
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev138)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev138))
        (tracepointer ev139)
    )
)

(:action movesync-activityo-ev183
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev183)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev183))
        (tracepointer ev184)
    )
)

(:action movesync-activityo-ev184
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev184)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev184))
        (tracepointer ev185)
    )
)

(:action movesync-activityo-ev222
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev222)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev222))
        (tracepointer ev223)
    )
)

(:action movesync-activityo-ev250
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev250)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev250))
        (tracepointer ev251)
    )
)

(:action movesync-activityo-ev271
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev271)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev271))
        (tracepointer ev272)
    )
)

(:action movesync-activityo-ev297
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev297)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev297))
        (tracepointer ev298)
    )
)

(:action movesync-activityo-ev300
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev300)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev300))
        (tracepointer ev301)
    )
)

(:action movesync-activityo-ev331
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev331)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev331))
        (tracepointer ev332)
    )
)

(:action movesync-activityo-ev369
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev369)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev369))
        (tracepointer ev370)
    )
)

(:action movesync-activityo-ev396
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev396)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev396))
        (tracepointer ev397)
    )
)

(:action movesync-activityo-ev426
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev426)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev426))
        (tracepointer ev427)
    )
)

(:action movesync-activityo-ev444
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev444)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev444))
        (tracepointer ev445)
    )
)

(:action movesync-activityo-ev451
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev451)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev451))
        (tracepointer ev452)
    )
)

(:action movesync-activityo-ev517
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev517)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev517))
        (tracepointer ev518)
    )
)

(:action movesync-activityo-ev547
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev547)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev547))
        (tracepointer ev548)
    )
)

(:action moveinthemodel-activityo
    :parameters ()
    :precondition
    (token t958)
    :effect
    (and
        (not (allowed))
        (not (token t958))
        (token t952)
        (increase (total-cost) 1)
    )
)

(:action moveinthemodel-generatedinv0
    :parameters ()
    :precondition
    (and
        (token t969)
        (token t971)
    )
    :effect
    (and
        (not (allowed))
        (not (token t969))
        (not (token t971))
        (token t973)
        (increase (total-cost) 0)
    )
)

(:action movesync-activityu-ev7
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev7)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev7))
        (tracepointer ev8)
    )
)

(:action movesync-activityu-ev59
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev59)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev59))
        (tracepointer ev60)
    )
)

(:action movesync-activityu-ev61
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev61)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev61))
        (tracepointer ev62)
    )
)

(:action movesync-activityu-ev117
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev117)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev117))
        (tracepointer ev118)
    )
)

(:action movesync-activityu-ev151
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev151)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev151))
        (tracepointer ev152)
    )
)

(:action movesync-activityu-ev152
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev152)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev152))
        (tracepointer ev153)
    )
)

(:action movesync-activityu-ev154
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev154)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev154))
        (tracepointer ev155)
    )
)

(:action movesync-activityu-ev179
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev179)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev179))
        (tracepointer ev180)
    )
)

(:action movesync-activityu-ev217
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev217)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev217))
        (tracepointer ev218)
    )
)

(:action movesync-activityu-ev265
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev265)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev265))
        (tracepointer ev266)
    )
)

(:action movesync-activityu-ev267
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev267)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev267))
        (tracepointer ev268)
    )
)

(:action movesync-activityu-ev312
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev312)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev312))
        (tracepointer ev313)
    )
)

(:action movesync-activityu-ev314
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev314)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev314))
        (tracepointer ev315)
    )
)

(:action movesync-activityu-ev332
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev332)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev332))
        (tracepointer ev333)
    )
)

(:action movesync-activityu-ev400
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev400)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev400))
        (tracepointer ev401)
    )
)

(:action movesync-activityu-ev439
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev439)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev439))
        (tracepointer ev440)
    )
)

(:action movesync-activityu-ev504
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev504)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev504))
        (tracepointer ev505)
    )
)

(:action movesync-activityu-ev516
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev516)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev516))
        (tracepointer ev517)
    )
)

(:action movesync-activityu-ev526
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev526)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev526))
        (tracepointer ev527)
    )
)

(:action movesync-activityu-ev532
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev532)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev532))
        (tracepointer ev533)
    )
)

(:action moveinthemodel-activityu
    :parameters ()
    :precondition
    (token t960)
    :effect
    (and
        (not (allowed))
        (not (token t960))
        (token t962)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityb-ev16
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev16)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev16))
        (tracepointer ev17)
    )
)

(:action movesync-activityb-ev35
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev35)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev35))
        (tracepointer ev36)
    )
)

(:action movesync-activityb-ev43
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev43)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev43))
        (tracepointer ev44)
    )
)

(:action movesync-activityb-ev53
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev53)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev53))
        (tracepointer ev54)
    )
)

(:action movesync-activityb-ev97
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev97)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev97))
        (tracepointer ev98)
    )
)

(:action movesync-activityb-ev98
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev98)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev98))
        (tracepointer ev99)
    )
)

(:action movesync-activityb-ev105
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev105)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev105))
        (tracepointer ev106)
    )
)

(:action movesync-activityb-ev118
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev118)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev118))
        (tracepointer ev119)
    )
)

(:action movesync-activityb-ev143
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev143)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev143))
        (tracepointer ev144)
    )
)

(:action movesync-activityb-ev162
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev162)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev162))
        (tracepointer ev163)
    )
)

(:action movesync-activityb-ev173
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev173)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev173))
        (tracepointer ev174)
    )
)

(:action movesync-activityb-ev175
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev175)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev175))
        (tracepointer ev176)
    )
)

(:action movesync-activityb-ev216
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev216)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev216))
        (tracepointer ev217)
    )
)

(:action movesync-activityb-ev229
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev229)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev229))
        (tracepointer ev230)
    )
)

(:action movesync-activityb-ev242
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev242)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev242))
        (tracepointer ev243)
    )
)

(:action movesync-activityb-ev247
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev247)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev247))
        (tracepointer ev248)
    )
)

(:action movesync-activityb-ev254
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev254)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev254))
        (tracepointer ev255)
    )
)

(:action movesync-activityb-ev259
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev259)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev259))
        (tracepointer ev260)
    )
)

(:action movesync-activityb-ev272
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev272)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev272))
        (tracepointer ev273)
    )
)

(:action movesync-activityb-ev275
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev275)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev275))
        (tracepointer ev276)
    )
)

(:action movesync-activityb-ev288
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev288)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev288))
        (tracepointer ev289)
    )
)

(:action movesync-activityb-ev306
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev306)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev306))
        (tracepointer ev307)
    )
)

(:action movesync-activityb-ev307
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev307)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev307))
        (tracepointer ev308)
    )
)

(:action movesync-activityb-ev318
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev318)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev318))
        (tracepointer ev319)
    )
)

(:action movesync-activityb-ev319
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev319)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev319))
        (tracepointer ev320)
    )
)

(:action movesync-activityb-ev328
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev328)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev328))
        (tracepointer ev329)
    )
)

(:action movesync-activityb-ev334
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev334)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev334))
        (tracepointer ev335)
    )
)

(:action movesync-activityb-ev356
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev356)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev356))
        (tracepointer ev357)
    )
)

(:action movesync-activityb-ev382
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev382)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev382))
        (tracepointer ev383)
    )
)

(:action movesync-activityb-ev421
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev421)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev421))
        (tracepointer ev422)
    )
)

(:action movesync-activityb-ev430
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev430)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev430))
        (tracepointer ev431)
    )
)

(:action movesync-activityb-ev445
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev445)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev445))
        (tracepointer ev446)
    )
)

(:action movesync-activityb-ev457
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev457)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev457))
        (tracepointer ev458)
    )
)

(:action movesync-activityb-ev470
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev470)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev470))
        (tracepointer ev471)
    )
)

(:action movesync-activityb-ev538
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev538)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev538))
        (tracepointer ev539)
    )
)

(:action movesync-activityb-ev539
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev539)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev539))
        (tracepointer ev540)
    )
)

(:action movesync-activityb-ev542
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev542)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev542))
        (tracepointer ev543)
    )
)

(:action movesync-activityb-ev546
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev546)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev546))
        (tracepointer ev547)
    )
)

(:action movesync-activityb-ev557
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev557)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev557))
        (tracepointer ev558)
    )
)

(:action moveinthemodel-activityb
    :parameters ()
    :precondition
    (token t951)
    :effect
    (and
        (not (allowed))
        (not (token t951))
        (token t924)
        (increase (total-cost) 1)
    )
)

(:action movesync-activitys-ev8
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev8)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev8))
        (tracepointer ev9)
    )
)

(:action movesync-activitys-ev62
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev62)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev62))
        (tracepointer ev63)
    )
)

(:action movesync-activitys-ev88
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev88)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev88))
        (tracepointer ev89)
    )
)

(:action movesync-activitys-ev190
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev190)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev190))
        (tracepointer ev191)
    )
)

(:action movesync-activitys-ev336
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev336)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev336))
        (tracepointer ev337)
    )
)

(:action movesync-activitys-ev375
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev375)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev375))
        (tracepointer ev376)
    )
)

(:action movesync-activitys-ev518
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev518)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev518))
        (tracepointer ev519)
    )
)

(:action movesync-activitys-ev556
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev556)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev556))
        (tracepointer ev557)
    )
)

(:action moveinthemodel-activitys
    :parameters ()
    :precondition
    (token t952)
    :effect
    (and
        (not (allowed))
        (not (token t952))
        (token t953)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityt-ev67
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev67)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev67))
        (tracepointer ev68)
    )
)

(:action movesync-activityt-ev79
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev79)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev79))
        (tracepointer ev80)
    )
)

(:action movesync-activityt-ev108
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev108)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev108))
        (tracepointer ev109)
    )
)

(:action movesync-activityt-ev142
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev142)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev142))
        (tracepointer ev143)
    )
)

(:action movesync-activityt-ev153
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev153)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev153))
        (tracepointer ev154)
    )
)

(:action movesync-activityt-ev195
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev195)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev195))
        (tracepointer ev196)
    )
)

(:action movesync-activityt-ev225
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev225)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev225))
        (tracepointer ev226)
    )
)

(:action movesync-activityt-ev253
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev253)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev253))
        (tracepointer ev254)
    )
)

(:action movesync-activityt-ev320
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev320)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev320))
        (tracepointer ev321)
    )
)

(:action movesync-activityt-ev380
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev380)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev380))
        (tracepointer ev381)
    )
)

(:action movesync-activityt-ev392
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev392)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev392))
        (tracepointer ev393)
    )
)

(:action movesync-activityt-ev398
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev398)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev398))
        (tracepointer ev399)
    )
)

(:action movesync-activityt-ev403
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev403)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev403))
        (tracepointer ev404)
    )
)

(:action movesync-activityt-ev425
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev425)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev425))
        (tracepointer ev426)
    )
)

(:action movesync-activityt-ev449
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev449)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev449))
        (tracepointer ev450)
    )
)

(:action movesync-activityt-ev468
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev468)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev468))
        (tracepointer ev469)
    )
)

(:action movesync-activityt-ev505
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev505)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev505))
        (tracepointer ev506)
    )
)

(:action movesync-activityt-ev540
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev540)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev540))
        (tracepointer ev541)
    )
)

(:action movesync-activityt-ev568
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev568)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev568))
        (tracepointer ev569)
    )
)

(:action moveinthemodel-activityt
    :parameters ()
    :precondition
    (token t961)
    :effect
    (and
        (not (allowed))
        (not (token t961))
        (token t960)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityf-ev4
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev4)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev4))
        (tracepointer ev5)
    )
)

(:action movesync-activityf-ev5
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev5)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev5))
        (tracepointer ev6)
    )
)

(:action movesync-activityf-ev15
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev15)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev15))
        (tracepointer ev16)
    )
)

(:action movesync-activityf-ev36
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev36)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev36))
        (tracepointer ev37)
    )
)

(:action movesync-activityf-ev41
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev41)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev41))
        (tracepointer ev42)
    )
)

(:action movesync-activityf-ev69
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev69)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev69))
        (tracepointer ev70)
    )
)

(:action movesync-activityf-ev70
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev70)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev70))
        (tracepointer ev71)
    )
)

(:action movesync-activityf-ev80
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev80)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev80))
        (tracepointer ev81)
    )
)

(:action movesync-activityf-ev81
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev81)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev81))
        (tracepointer ev82)
    )
)

(:action movesync-activityf-ev87
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev87)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev87))
        (tracepointer ev88)
    )
)

(:action movesync-activityf-ev93
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev93)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev93))
        (tracepointer ev94)
    )
)

(:action movesync-activityf-ev95
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev95)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev95))
        (tracepointer ev96)
    )
)

(:action movesync-activityf-ev107
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev107)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev107))
        (tracepointer ev108)
    )
)

(:action movesync-activityf-ev109
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev109)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev109))
        (tracepointer ev110)
    )
)

(:action movesync-activityf-ev112
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev112)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev112))
        (tracepointer ev113)
    )
)

(:action movesync-activityf-ev116
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev116)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev116))
        (tracepointer ev117)
    )
)

(:action movesync-activityf-ev123
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev123)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev123))
        (tracepointer ev124)
    )
)

(:action movesync-activityf-ev125
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev125)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev125))
        (tracepointer ev126)
    )
)

(:action movesync-activityf-ev137
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev137)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev137))
        (tracepointer ev138)
    )
)

(:action movesync-activityf-ev145
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev145)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev145))
        (tracepointer ev146)
    )
)

(:action movesync-activityf-ev158
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev158)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev158))
        (tracepointer ev159)
    )
)

(:action movesync-activityf-ev165
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev165)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev165))
        (tracepointer ev166)
    )
)

(:action movesync-activityf-ev168
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev168)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev168))
        (tracepointer ev169)
    )
)

(:action movesync-activityf-ev171
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev171)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev171))
        (tracepointer ev172)
    )
)

(:action movesync-activityf-ev193
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev193)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev193))
        (tracepointer ev194)
    )
)

(:action movesync-activityf-ev204
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev204)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev204))
        (tracepointer ev205)
    )
)

(:action movesync-activityf-ev224
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev224)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev224))
        (tracepointer ev225)
    )
)

(:action movesync-activityf-ev230
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev230)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev230))
        (tracepointer ev231)
    )
)

(:action movesync-activityf-ev232
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev232)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev232))
        (tracepointer ev233)
    )
)

(:action movesync-activityf-ev234
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev234)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev234))
        (tracepointer ev235)
    )
)

(:action movesync-activityf-ev245
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev245)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev245))
        (tracepointer ev246)
    )
)

(:action movesync-activityf-ev257
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev257)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev257))
        (tracepointer ev258)
    )
)

(:action movesync-activityf-ev294
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev294)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev294))
        (tracepointer ev295)
    )
)

(:action movesync-activityf-ev298
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev298)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev298))
        (tracepointer ev299)
    )
)

(:action movesync-activityf-ev315
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev315)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev315))
        (tracepointer ev316)
    )
)

(:action movesync-activityf-ev335
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev335)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev335))
        (tracepointer ev336)
    )
)

(:action movesync-activityf-ev344
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev344)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev344))
        (tracepointer ev345)
    )
)

(:action movesync-activityf-ev355
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev355)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev355))
        (tracepointer ev356)
    )
)

(:action movesync-activityf-ev365
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev365)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev365))
        (tracepointer ev366)
    )
)

(:action movesync-activityf-ev371
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev371)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev371))
        (tracepointer ev372)
    )
)

(:action movesync-activityf-ev374
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev374)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev374))
        (tracepointer ev375)
    )
)

(:action movesync-activityf-ev377
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev377)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev377))
        (tracepointer ev378)
    )
)

(:action movesync-activityf-ev395
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev395)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev395))
        (tracepointer ev396)
    )
)

(:action movesync-activityf-ev405
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev405)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev405))
        (tracepointer ev406)
    )
)

(:action movesync-activityf-ev412
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev412)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev412))
        (tracepointer ev413)
    )
)

(:action movesync-activityf-ev415
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev415)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev415))
        (tracepointer ev416)
    )
)

(:action movesync-activityf-ev422
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev422)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev422))
        (tracepointer ev423)
    )
)

(:action movesync-activityf-ev424
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev424)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev424))
        (tracepointer ev425)
    )
)

(:action movesync-activityf-ev434
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev434)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev434))
        (tracepointer ev435)
    )
)

(:action movesync-activityf-ev442
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev442)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev442))
        (tracepointer ev443)
    )
)

(:action movesync-activityf-ev460
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev460)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev460))
        (tracepointer ev461)
    )
)

(:action movesync-activityf-ev475
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev475)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev475))
        (tracepointer ev476)
    )
)

(:action movesync-activityf-ev483
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev483)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev483))
        (tracepointer ev484)
    )
)

(:action movesync-activityf-ev487
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev487)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev487))
        (tracepointer ev488)
    )
)

(:action movesync-activityf-ev499
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev499)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev499))
        (tracepointer ev500)
    )
)

(:action movesync-activityf-ev524
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev524)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev524))
        (tracepointer ev525)
    )
)

(:action movesync-activityf-ev525
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev525)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev525))
        (tracepointer ev526)
    )
)

(:action movesync-activityf-ev537
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev537)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev537))
        (tracepointer ev538)
    )
)

(:action movesync-activityf-ev551
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev551)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev551))
        (tracepointer ev552)
    )
)

(:action moveinthemodel-activityf
    :parameters ()
    :precondition
    (token t966)
    :effect
    (and
        (not (allowed))
        (not (token t966))
        (token t951)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityh-ev32
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev32)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev32))
        (tracepointer ev33)
    )
)

(:action movesync-activityh-ev52
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev52)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev52))
        (tracepointer ev53)
    )
)

(:action movesync-activityh-ev77
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev77)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev77))
        (tracepointer ev78)
    )
)

(:action movesync-activityh-ev89
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev89)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev89))
        (tracepointer ev90)
    )
)

(:action movesync-activityh-ev121
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev121)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev121))
        (tracepointer ev122)
    )
)

(:action movesync-activityh-ev132
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev132)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev132))
        (tracepointer ev133)
    )
)

(:action movesync-activityh-ev209
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev209)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev209))
        (tracepointer ev210)
    )
)

(:action movesync-activityh-ev244
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev244)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev244))
        (tracepointer ev245)
    )
)

(:action movesync-activityh-ev246
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev246)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev246))
        (tracepointer ev247)
    )
)

(:action movesync-activityh-ev291
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev291)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev291))
        (tracepointer ev292)
    )
)

(:action movesync-activityh-ev301
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev301)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev301))
        (tracepointer ev302)
    )
)

(:action movesync-activityh-ev327
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev327)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev327))
        (tracepointer ev328)
    )
)

(:action movesync-activityh-ev330
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev330)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev330))
        (tracepointer ev331)
    )
)

(:action movesync-activityh-ev367
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev367)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev367))
        (tracepointer ev368)
    )
)

(:action movesync-activityh-ev387
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev387)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev387))
        (tracepointer ev388)
    )
)

(:action movesync-activityh-ev390
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev390)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev390))
        (tracepointer ev391)
    )
)

(:action movesync-activityh-ev433
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev433)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev433))
        (tracepointer ev434)
    )
)

(:action movesync-activityh-ev463
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev463)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev463))
        (tracepointer ev464)
    )
)

(:action movesync-activityh-ev479
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev479)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev479))
        (tracepointer ev480)
    )
)

(:action movesync-activityh-ev523
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev523)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev523))
        (tracepointer ev524)
    )
)

(:action moveinthemodel-activityh
    :parameters ()
    :precondition
    (token t964)
    :effect
    (and
        (not (allowed))
        (not (token t964))
        (token t949)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityi-ev24
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev24)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev24))
        (tracepointer ev25)
    )
)

(:action movesync-activityi-ev99
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev99)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev99))
        (tracepointer ev100)
    )
)

(:action movesync-activityi-ev169
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev169)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev169))
        (tracepointer ev170)
    )
)

(:action movesync-activityi-ev188
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev188)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev188))
        (tracepointer ev189)
    )
)

(:action movesync-activityi-ev286
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev286)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev286))
        (tracepointer ev287)
    )
)

(:action movesync-activityi-ev309
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev309)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev309))
        (tracepointer ev310)
    )
)

(:action movesync-activityi-ev337
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev337)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev337))
        (tracepointer ev338)
    )
)

(:action movesync-activityi-ev370
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev370)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev370))
        (tracepointer ev371)
    )
)

(:action movesync-activityi-ev417
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev417)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev417))
        (tracepointer ev418)
    )
)

(:action movesync-activityi-ev418
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev418)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev418))
        (tracepointer ev419)
    )
)

(:action movesync-activityi-ev428
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev428)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev428))
        (tracepointer ev429)
    )
)

(:action movesync-activityi-ev431
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev431)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev431))
        (tracepointer ev432)
    )
)

(:action movesync-activityi-ev456
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev456)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev456))
        (tracepointer ev457)
    )
)

(:action movesync-activityi-ev459
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev459)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev459))
        (tracepointer ev460)
    )
)

(:action movesync-activityi-ev461
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev461)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev461))
        (tracepointer ev462)
    )
)

(:action movesync-activityi-ev464
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev464)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev464))
        (tracepointer ev465)
    )
)

(:action movesync-activityi-ev500
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev500)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev500))
        (tracepointer ev501)
    )
)

(:action movesync-activityi-ev508
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev508)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev508))
        (tracepointer ev509)
    )
)

(:action movesync-activityi-ev534
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev534)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev534))
        (tracepointer ev535)
    )
)

(:action movesync-activityi-ev558
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev558)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev558))
        (tracepointer ev559)
    )
)

(:action moveinthemodel-activityi
    :parameters ()
    :precondition
    (token t974)
    :effect
    (and
        (not (allowed))
        (not (token t974))
        (token t972)
        (increase (total-cost) 1)
    )
)

(:action movesync-activitym-ev11
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev11)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev11))
        (tracepointer ev12)
    )
)

(:action movesync-activitym-ev30
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev30)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev30))
        (tracepointer ev31)
    )
)

(:action movesync-activitym-ev44
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev44)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev44))
        (tracepointer ev45)
    )
)

(:action movesync-activitym-ev101
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev101)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev101))
        (tracepointer ev102)
    )
)

(:action movesync-activitym-ev111
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev111)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev111))
        (tracepointer ev112)
    )
)

(:action movesync-activitym-ev129
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev129)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev129))
        (tracepointer ev130)
    )
)

(:action movesync-activitym-ev135
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev135)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev135))
        (tracepointer ev136)
    )
)

(:action movesync-activitym-ev214
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev214)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev214))
        (tracepointer ev215)
    )
)

(:action movesync-activitym-ev251
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev251)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev251))
        (tracepointer ev252)
    )
)

(:action movesync-activitym-ev261
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev261)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev261))
        (tracepointer ev262)
    )
)

(:action movesync-activitym-ev262
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev262)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev262))
        (tracepointer ev263)
    )
)

(:action movesync-activitym-ev264
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev264)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev264))
        (tracepointer ev265)
    )
)

(:action movesync-activitym-ev273
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev273)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev273))
        (tracepointer ev274)
    )
)

(:action movesync-activitym-ev310
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev310)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev310))
        (tracepointer ev311)
    )
)

(:action movesync-activitym-ev383
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev383)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev383))
        (tracepointer ev384)
    )
)

(:action movesync-activitym-ev436
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev436)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev436))
        (tracepointer ev437)
    )
)

(:action movesync-activitym-ev474
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev474)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev474))
        (tracepointer ev475)
    )
)

(:action movesync-activitym-ev489
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev489)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev489))
        (tracepointer ev490)
    )
)

(:action movesync-activitym-ev490
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev490)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev490))
        (tracepointer ev491)
    )
)

(:action movesync-activitym-ev570
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev570)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev570))
        (tracepointer evend)
    )
)

(:action moveinthemodel-activitym
    :parameters ()
    :precondition
    (token t956)
    :effect
    (and
        (not (allowed))
        (not (token t956))
        (token t955)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityg-ev9
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev9)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev9))
        (tracepointer ev10)
    )
)

(:action movesync-activityg-ev156
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev156)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev156))
        (tracepointer ev157)
    )
)

(:action movesync-activityg-ev177
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev177)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev177))
        (tracepointer ev178)
    )
)

(:action movesync-activityg-ev178
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev178)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev178))
        (tracepointer ev179)
    )
)

(:action movesync-activityg-ev185
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev185)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev185))
        (tracepointer ev186)
    )
)

(:action movesync-activityg-ev192
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev192)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev192))
        (tracepointer ev193)
    )
)

(:action movesync-activityg-ev202
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev202)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev202))
        (tracepointer ev203)
    )
)

(:action movesync-activityg-ev208
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev208)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev208))
        (tracepointer ev209)
    )
)

(:action movesync-activityg-ev228
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev228)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev228))
        (tracepointer ev229)
    )
)

(:action movesync-activityg-ev231
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev231)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev231))
        (tracepointer ev232)
    )
)

(:action movesync-activityg-ev279
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev279)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev279))
        (tracepointer ev280)
    )
)

(:action movesync-activityg-ev302
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev302)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev302))
        (tracepointer ev303)
    )
)

(:action movesync-activityg-ev317
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev317)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev317))
        (tracepointer ev318)
    )
)

(:action movesync-activityg-ev325
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev325)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev325))
        (tracepointer ev326)
    )
)

(:action movesync-activityg-ev360
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev360)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev360))
        (tracepointer ev361)
    )
)

(:action movesync-activityg-ev378
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev378)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev378))
        (tracepointer ev379)
    )
)

(:action movesync-activityg-ev443
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev443)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev443))
        (tracepointer ev444)
    )
)

(:action movesync-activityg-ev513
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev513)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev513))
        (tracepointer ev514)
    )
)

(:action movesync-activityg-ev548
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev548)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev548))
        (tracepointer ev549)
    )
)

(:action moveinthemodel-activityg
    :parameters ()
    :precondition
    (token t951)
    :effect
    (and
        (not (allowed))
        (not (token t951))
        (token t963)
        (increase (total-cost) 1)
    )
)

(:action moveinthemodel-generatedinv1
    :parameters ()
    :precondition
    (token t963)
    :effect
    (and
        (not (allowed))
        (not (token t963))
        (token t961)
        (token t956)
        (token t958)
        (token t974)
        (increase (total-cost) 0)
    )
)

(:action moveinthemodel-generatedinv2
    :parameters ()
    :precondition
    (token t972)
    :effect
    (and
        (not (allowed))
        (not (token t972))
        (token t968)
        (token t970)
        (increase (total-cost) 0)
    )
)

(:action movesync-activityq-ev48
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev48)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev48))
        (tracepointer ev49)
    )
)

(:action movesync-activityq-ev60
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev60)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev60))
        (tracepointer ev61)
    )
)

(:action movesync-activityq-ev167
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev167)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev167))
        (tracepointer ev168)
    )
)

(:action movesync-activityq-ev200
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev200)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev200))
        (tracepointer ev201)
    )
)

(:action movesync-activityq-ev276
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev276)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev276))
        (tracepointer ev277)
    )
)

(:action movesync-activityq-ev361
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev361)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev361))
        (tracepointer ev362)
    )
)

(:action moveinthemodel-activityq
    :parameters ()
    :precondition
    (token t952)
    :effect
    (and
        (not (allowed))
        (not (token t952))
        (token t953)
        (increase (total-cost) 1)
    )
)

(:action movesync-activitya-ev1
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev1)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev1))
        (tracepointer ev2)
    )
)

(:action movesync-activitya-ev2
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev2)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev2))
        (tracepointer ev3)
    )
)

(:action movesync-activitya-ev27
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev27)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev27))
        (tracepointer ev28)
    )
)

(:action movesync-activitya-ev28
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev28)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev28))
        (tracepointer ev29)
    )
)

(:action movesync-activitya-ev34
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev34)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev34))
        (tracepointer ev35)
    )
)

(:action movesync-activitya-ev37
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev37)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev37))
        (tracepointer ev38)
    )
)

(:action movesync-activitya-ev71
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev71)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev71))
        (tracepointer ev72)
    )
)

(:action movesync-activitya-ev85
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev85)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev85))
        (tracepointer ev86)
    )
)

(:action movesync-activitya-ev122
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev122)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev122))
        (tracepointer ev123)
    )
)

(:action movesync-activitya-ev146
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev146)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev146))
        (tracepointer ev147)
    )
)

(:action movesync-activitya-ev176
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev176)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev176))
        (tracepointer ev177)
    )
)

(:action movesync-activitya-ev199
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev199)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev199))
        (tracepointer ev200)
    )
)

(:action movesync-activitya-ev210
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev210)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev210))
        (tracepointer ev211)
    )
)

(:action movesync-activitya-ev213
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev213)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev213))
        (tracepointer ev214)
    )
)

(:action movesync-activitya-ev263
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev263)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev263))
        (tracepointer ev264)
    )
)

(:action movesync-activitya-ev268
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev268)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev268))
        (tracepointer ev269)
    )
)

(:action movesync-activitya-ev280
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev280)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev280))
        (tracepointer ev281)
    )
)

(:action movesync-activitya-ev287
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev287)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev287))
        (tracepointer ev288)
    )
)

(:action movesync-activitya-ev311
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev311)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev311))
        (tracepointer ev312)
    )
)

(:action movesync-activitya-ev363
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev363)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev363))
        (tracepointer ev364)
    )
)

(:action movesync-activitya-ev364
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev364)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev364))
        (tracepointer ev365)
    )
)

(:action movesync-activitya-ev372
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev372)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev372))
        (tracepointer ev373)
    )
)

(:action movesync-activitya-ev384
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev384)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev384))
        (tracepointer ev385)
    )
)

(:action movesync-activitya-ev401
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev401)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev401))
        (tracepointer ev402)
    )
)

(:action movesync-activitya-ev408
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev408)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev408))
        (tracepointer ev409)
    )
)

(:action movesync-activitya-ev413
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev413)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev413))
        (tracepointer ev414)
    )
)

(:action movesync-activitya-ev419
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev419)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev419))
        (tracepointer ev420)
    )
)

(:action movesync-activitya-ev435
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev435)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev435))
        (tracepointer ev436)
    )
)

(:action movesync-activitya-ev441
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev441)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev441))
        (tracepointer ev442)
    )
)

(:action movesync-activitya-ev480
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev480)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev480))
        (tracepointer ev481)
    )
)

(:action movesync-activitya-ev485
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev485)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev485))
        (tracepointer ev486)
    )
)

(:action movesync-activitya-ev486
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev486)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev486))
        (tracepointer ev487)
    )
)

(:action movesync-activitya-ev522
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev522)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev522))
        (tracepointer ev523)
    )
)

(:action movesync-activitya-ev528
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev528)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev528))
        (tracepointer ev529)
    )
)

(:action movesync-activitya-ev536
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev536)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev536))
        (tracepointer ev537)
    )
)

(:action movesync-activitya-ev553
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev553)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev553))
        (tracepointer ev554)
    )
)

(:action movesync-activitya-ev560
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev560)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev560))
        (tracepointer ev561)
    )
)

(:action movesync-activitya-ev566
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev566)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev566))
        (tracepointer ev567)
    )
)

(:action moveinthemodel-activitya
    :parameters ()
    :precondition
    (token t923)
    :effect
    (and
        (not (allowed))
        (not (token t923))
        (token t949)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityp-ev54
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev54)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev54))
        (tracepointer ev55)
    )
)

(:action movesync-activityp-ev63
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev63)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev63))
        (tracepointer ev64)
    )
)

(:action movesync-activityp-ev82
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev82)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev82))
        (tracepointer ev83)
    )
)

(:action movesync-activityp-ev114
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev114)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev114))
        (tracepointer ev115)
    )
)

(:action movesync-activityp-ev130
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev130)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev130))
        (tracepointer ev131)
    )
)

(:action movesync-activityp-ev140
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev140)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev140))
        (tracepointer ev141)
    )
)

(:action movesync-activityp-ev150
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev150)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev150))
        (tracepointer ev151)
    )
)

(:action movesync-activityp-ev159
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev159)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev159))
        (tracepointer ev160)
    )
)

(:action movesync-activityp-ev166
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev166)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev166))
        (tracepointer ev167)
    )
)

(:action movesync-activityp-ev205
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev205)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev205))
        (tracepointer ev206)
    )
)

(:action movesync-activityp-ev236
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev236)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev236))
        (tracepointer ev237)
    )
)

(:action movesync-activityp-ev277
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev277)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev277))
        (tracepointer ev278)
    )
)

(:action movesync-activityp-ev308
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev308)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev308))
        (tracepointer ev309)
    )
)

(:action movesync-activityp-ev341
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev341)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev341))
        (tracepointer ev342)
    )
)

(:action movesync-activityp-ev407
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev407)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev407))
        (tracepointer ev408)
    )
)

(:action movesync-activityp-ev438
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev438)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev438))
        (tracepointer ev439)
    )
)

(:action movesync-activityp-ev497
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev497)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev497))
        (tracepointer ev498)
    )
)

(:action movesync-activityp-ev498
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev498)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev498))
        (tracepointer ev499)
    )
)

(:action movesync-activityp-ev520
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev520)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev520))
        (tracepointer ev521)
    )
)

(:action movesync-activityp-ev555
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev555)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev555))
        (tracepointer ev556)
    )
)

(:action moveinthemodel-activityp
    :parameters ()
    :precondition
    (token t953)
    :effect
    (and
        (not (allowed))
        (not (token t953))
        (token t959)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityc-ev6
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev6)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev6))
        (tracepointer ev7)
    )
)

(:action movesync-activityc-ev20
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev20)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev20))
        (tracepointer ev21)
    )
)

(:action movesync-activityc-ev23
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev23)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev23))
        (tracepointer ev24)
    )
)

(:action movesync-activityc-ev25
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev25)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev25))
        (tracepointer ev26)
    )
)

(:action movesync-activityc-ev33
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev33)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev33))
        (tracepointer ev34)
    )
)

(:action movesync-activityc-ev56
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev56)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev56))
        (tracepointer ev57)
    )
)

(:action movesync-activityc-ev66
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev66)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev66))
        (tracepointer ev67)
    )
)

(:action movesync-activityc-ev74
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev74)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev74))
        (tracepointer ev75)
    )
)

(:action movesync-activityc-ev83
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev83)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev83))
        (tracepointer ev84)
    )
)

(:action movesync-activityc-ev90
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev90)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev90))
        (tracepointer ev91)
    )
)

(:action movesync-activityc-ev103
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev103)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev103))
        (tracepointer ev104)
    )
)

(:action movesync-activityc-ev104
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev104)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev104))
        (tracepointer ev105)
    )
)

(:action movesync-activityc-ev115
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev115)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev115))
        (tracepointer ev116)
    )
)

(:action movesync-activityc-ev124
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev124)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev124))
        (tracepointer ev125)
    )
)

(:action movesync-activityc-ev127
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev127)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev127))
        (tracepointer ev128)
    )
)

(:action movesync-activityc-ev128
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev128)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev128))
        (tracepointer ev129)
    )
)

(:action movesync-activityc-ev157
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev157)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev157))
        (tracepointer ev158)
    )
)

(:action movesync-activityc-ev174
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev174)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev174))
        (tracepointer ev175)
    )
)

(:action movesync-activityc-ev186
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev186)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev186))
        (tracepointer ev187)
    )
)

(:action movesync-activityc-ev191
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev191)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev191))
        (tracepointer ev192)
    )
)

(:action movesync-activityc-ev196
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev196)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev196))
        (tracepointer ev197)
    )
)

(:action movesync-activityc-ev201
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev201)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev201))
        (tracepointer ev202)
    )
)

(:action movesync-activityc-ev203
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev203)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev203))
        (tracepointer ev204)
    )
)

(:action movesync-activityc-ev207
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev207)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev207))
        (tracepointer ev208)
    )
)

(:action movesync-activityc-ev212
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev212)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev212))
        (tracepointer ev213)
    )
)

(:action movesync-activityc-ev219
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev219)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev219))
        (tracepointer ev220)
    )
)

(:action movesync-activityc-ev252
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev252)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev252))
        (tracepointer ev253)
    )
)

(:action movesync-activityc-ev258
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev258)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev258))
        (tracepointer ev259)
    )
)

(:action movesync-activityc-ev281
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev281)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev281))
        (tracepointer ev282)
    )
)

(:action movesync-activityc-ev283
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev283)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev283))
        (tracepointer ev284)
    )
)

(:action movesync-activityc-ev304
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev304)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev304))
        (tracepointer ev305)
    )
)

(:action movesync-activityc-ev321
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev321)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev321))
        (tracepointer ev322)
    )
)

(:action movesync-activityc-ev322
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev322)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev322))
        (tracepointer ev323)
    )
)

(:action movesync-activityc-ev326
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev326)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev326))
        (tracepointer ev327)
    )
)

(:action movesync-activityc-ev329
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev329)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev329))
        (tracepointer ev330)
    )
)

(:action movesync-activityc-ev342
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev342)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev342))
        (tracepointer ev343)
    )
)

(:action movesync-activityc-ev343
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev343)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev343))
        (tracepointer ev344)
    )
)

(:action movesync-activityc-ev346
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev346)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev346))
        (tracepointer ev347)
    )
)

(:action movesync-activityc-ev347
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev347)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev347))
        (tracepointer ev348)
    )
)

(:action movesync-activityc-ev348
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev348)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev348))
        (tracepointer ev349)
    )
)

(:action movesync-activityc-ev358
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev358)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev358))
        (tracepointer ev359)
    )
)

(:action movesync-activityc-ev373
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev373)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev373))
        (tracepointer ev374)
    )
)

(:action movesync-activityc-ev389
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev389)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev389))
        (tracepointer ev390)
    )
)

(:action movesync-activityc-ev393
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev393)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev393))
        (tracepointer ev394)
    )
)

(:action movesync-activityc-ev414
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev414)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev414))
        (tracepointer ev415)
    )
)

(:action movesync-activityc-ev429
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev429)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev429))
        (tracepointer ev430)
    )
)

(:action movesync-activityc-ev447
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev447)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev447))
        (tracepointer ev448)
    )
)

(:action movesync-activityc-ev465
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev465)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev465))
        (tracepointer ev466)
    )
)

(:action movesync-activityc-ev472
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev472)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev472))
        (tracepointer ev473)
    )
)

(:action movesync-activityc-ev493
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev493)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev493))
        (tracepointer ev494)
    )
)

(:action movesync-activityc-ev509
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev509)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev509))
        (tracepointer ev510)
    )
)

(:action movesync-activityc-ev511
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev511)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev511))
        (tracepointer ev512)
    )
)

(:action movesync-activityc-ev515
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev515)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev515))
        (tracepointer ev516)
    )
)

(:action movesync-activityc-ev519
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev519)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev519))
        (tracepointer ev520)
    )
)

(:action movesync-activityc-ev531
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev531)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev531))
        (tracepointer ev532)
    )
)

(:action movesync-activityc-ev544
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev544)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev544))
        (tracepointer ev545)
    )
)

(:action movesync-activityc-ev552
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev552)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev552))
        (tracepointer ev553)
    )
)

(:action movesync-activityc-ev561
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev561)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev561))
        (tracepointer ev562)
    )
)

(:action moveinthemodel-activityc
    :parameters ()
    :precondition
    (token t949)
    :effect
    (and
        (not (allowed))
        (not (token t949))
        (token t965)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityn-ev29
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev29)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev29))
        (tracepointer ev30)
    )
)

(:action movesync-activityn-ev40
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev40)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev40))
        (tracepointer ev41)
    )
)

(:action movesync-activityn-ev42
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev42)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev42))
        (tracepointer ev43)
    )
)

(:action movesync-activityn-ev47
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev47)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev47))
        (tracepointer ev48)
    )
)

(:action movesync-activityn-ev49
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev49)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev49))
        (tracepointer ev50)
    )
)

(:action movesync-activityn-ev58
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev58)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev58))
        (tracepointer ev59)
    )
)

(:action movesync-activityn-ev73
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev73)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev73))
        (tracepointer ev74)
    )
)

(:action movesync-activityn-ev76
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev76)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev76))
        (tracepointer ev77)
    )
)

(:action movesync-activityn-ev113
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev113)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev113))
        (tracepointer ev114)
    )
)

(:action movesync-activityn-ev144
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev144)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev144))
        (tracepointer ev145)
    )
)

(:action movesync-activityn-ev164
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev164)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev164))
        (tracepointer ev165)
    )
)

(:action movesync-activityn-ev233
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev233)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev233))
        (tracepointer ev234)
    )
)

(:action movesync-activityn-ev274
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev274)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev274))
        (tracepointer ev275)
    )
)

(:action movesync-activityn-ev349
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev349)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev349))
        (tracepointer ev350)
    )
)

(:action movesync-activityn-ev351
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev351)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev351))
        (tracepointer ev352)
    )
)

(:action movesync-activityn-ev354
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev354)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev354))
        (tracepointer ev355)
    )
)

(:action movesync-activityn-ev404
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev404)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev404))
        (tracepointer ev405)
    )
)

(:action movesync-activityn-ev455
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev455)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev455))
        (tracepointer ev456)
    )
)

(:action movesync-activityn-ev467
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev467)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev467))
        (tracepointer ev468)
    )
)

(:action movesync-activityn-ev549
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev549)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev549))
        (tracepointer ev550)
    )
)

(:action moveinthemodel-activityn
    :parameters ()
    :precondition
    (token t955)
    :effect
    (and
        (not (allowed))
        (not (token t955))
        (token t957)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityl-ev14
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev14)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev14))
        (tracepointer ev15)
    )
)

(:action movesync-activityl-ev17
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev17)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev17))
        (tracepointer ev18)
    )
)

(:action movesync-activityl-ev31
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev31)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev31))
        (tracepointer ev32)
    )
)

(:action movesync-activityl-ev91
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev91)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev91))
        (tracepointer ev92)
    )
)

(:action movesync-activityl-ev181
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev181)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev181))
        (tracepointer ev182)
    )
)

(:action movesync-activityl-ev182
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev182)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev182))
        (tracepointer ev183)
    )
)

(:action movesync-activityl-ev187
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev187)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev187))
        (tracepointer ev188)
    )
)

(:action movesync-activityl-ev269
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev269)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev269))
        (tracepointer ev270)
    )
)

(:action movesync-activityl-ev285
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev285)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev285))
        (tracepointer ev286)
    )
)

(:action movesync-activityl-ev290
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev290)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev290))
        (tracepointer ev291)
    )
)

(:action movesync-activityl-ev295
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev295)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev295))
        (tracepointer ev296)
    )
)

(:action movesync-activityl-ev296
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev296)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev296))
        (tracepointer ev297)
    )
)

(:action movesync-activityl-ev313
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev313)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev313))
        (tracepointer ev314)
    )
)

(:action movesync-activityl-ev350
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev350)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev350))
        (tracepointer ev351)
    )
)

(:action movesync-activityl-ev388
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev388)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev388))
        (tracepointer ev389)
    )
)

(:action movesync-activityl-ev458
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev458)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev458))
        (tracepointer ev459)
    )
)

(:action movesync-activityl-ev476
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev476)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev476))
        (tracepointer ev477)
    )
)

(:action movesync-activityl-ev484
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev484)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev484))
        (tracepointer ev485)
    )
)

(:action movesync-activityl-ev496
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev496)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev496))
        (tracepointer ev497)
    )
)

(:action movesync-activityl-ev565
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev565)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev565))
        (tracepointer ev566)
    )
)

(:action moveinthemodel-activityl
    :parameters ()
    :precondition
    (token t970)
    :effect
    (and
        (not (allowed))
        (not (token t970))
        (token t971)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityd-ev10
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev10)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev10))
        (tracepointer ev11)
    )
)

(:action movesync-activityd-ev19
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev19)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev19))
        (tracepointer ev20)
    )
)

(:action movesync-activityd-ev22
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev22)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev22))
        (tracepointer ev23)
    )
)

(:action movesync-activityd-ev39
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev39)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev39))
        (tracepointer ev40)
    )
)

(:action movesync-activityd-ev55
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev55)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev55))
        (tracepointer ev56)
    )
)

(:action movesync-activityd-ev84
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev84)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev84))
        (tracepointer ev85)
    )
)

(:action movesync-activityd-ev86
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev86)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev86))
        (tracepointer ev87)
    )
)

(:action movesync-activityd-ev120
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev120)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev120))
        (tracepointer ev121)
    )
)

(:action movesync-activityd-ev141
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev141)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev141))
        (tracepointer ev142)
    )
)

(:action movesync-activityd-ev147
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev147)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev147))
        (tracepointer ev148)
    )
)

(:action movesync-activityd-ev189
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev189)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev189))
        (tracepointer ev190)
    )
)

(:action movesync-activityd-ev198
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev198)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev198))
        (tracepointer ev199)
    )
)

(:action movesync-activityd-ev206
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev206)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev206))
        (tracepointer ev207)
    )
)

(:action movesync-activityd-ev211
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev211)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev211))
        (tracepointer ev212)
    )
)

(:action movesync-activityd-ev218
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev218)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev218))
        (tracepointer ev219)
    )
)

(:action movesync-activityd-ev220
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev220)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev220))
        (tracepointer ev221)
    )
)

(:action movesync-activityd-ev237
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev237)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev237))
        (tracepointer ev238)
    )
)

(:action movesync-activityd-ev238
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev238)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev238))
        (tracepointer ev239)
    )
)

(:action movesync-activityd-ev239
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev239)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev239))
        (tracepointer ev240)
    )
)

(:action movesync-activityd-ev243
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev243)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev243))
        (tracepointer ev244)
    )
)

(:action movesync-activityd-ev248
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev248)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev248))
        (tracepointer ev249)
    )
)

(:action movesync-activityd-ev249
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev249)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev249))
        (tracepointer ev250)
    )
)

(:action movesync-activityd-ev260
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev260)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev260))
        (tracepointer ev261)
    )
)

(:action movesync-activityd-ev266
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev266)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev266))
        (tracepointer ev267)
    )
)

(:action movesync-activityd-ev282
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev282)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev282))
        (tracepointer ev283)
    )
)

(:action movesync-activityd-ev289
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev289)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev289))
        (tracepointer ev290)
    )
)

(:action movesync-activityd-ev303
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev303)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev303))
        (tracepointer ev304)
    )
)

(:action movesync-activityd-ev333
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev333)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev333))
        (tracepointer ev334)
    )
)

(:action movesync-activityd-ev339
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev339)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev339))
        (tracepointer ev340)
    )
)

(:action movesync-activityd-ev340
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev340)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev340))
        (tracepointer ev341)
    )
)

(:action movesync-activityd-ev352
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev352)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev352))
        (tracepointer ev353)
    )
)

(:action movesync-activityd-ev357
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev357)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev357))
        (tracepointer ev358)
    )
)

(:action movesync-activityd-ev362
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev362)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev362))
        (tracepointer ev363)
    )
)

(:action movesync-activityd-ev366
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev366)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev366))
        (tracepointer ev367)
    )
)

(:action movesync-activityd-ev391
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev391)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev391))
        (tracepointer ev392)
    )
)

(:action movesync-activityd-ev394
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev394)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev394))
        (tracepointer ev395)
    )
)

(:action movesync-activityd-ev406
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev406)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev406))
        (tracepointer ev407)
    )
)

(:action movesync-activityd-ev411
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev411)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev411))
        (tracepointer ev412)
    )
)

(:action movesync-activityd-ev416
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev416)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev416))
        (tracepointer ev417)
    )
)

(:action movesync-activityd-ev427
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev427)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev427))
        (tracepointer ev428)
    )
)

(:action movesync-activityd-ev437
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev437)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev437))
        (tracepointer ev438)
    )
)

(:action movesync-activityd-ev453
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev453)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev453))
        (tracepointer ev454)
    )
)

(:action movesync-activityd-ev466
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev466)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev466))
        (tracepointer ev467)
    )
)

(:action movesync-activityd-ev471
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev471)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev471))
        (tracepointer ev472)
    )
)

(:action movesync-activityd-ev473
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev473)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev473))
        (tracepointer ev474)
    )
)

(:action movesync-activityd-ev477
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev477)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev477))
        (tracepointer ev478)
    )
)

(:action movesync-activityd-ev481
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev481)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev481))
        (tracepointer ev482)
    )
)

(:action movesync-activityd-ev501
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev501)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev501))
        (tracepointer ev502)
    )
)

(:action movesync-activityd-ev503
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev503)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev503))
        (tracepointer ev504)
    )
)

(:action movesync-activityd-ev507
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev507)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev507))
        (tracepointer ev508)
    )
)

(:action movesync-activityd-ev510
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev510)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev510))
        (tracepointer ev511)
    )
)

(:action movesync-activityd-ev512
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev512)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev512))
        (tracepointer ev513)
    )
)

(:action movesync-activityd-ev527
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev527)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev527))
        (tracepointer ev528)
    )
)

(:action movesync-activityd-ev533
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev533)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev533))
        (tracepointer ev534)
    )
)

(:action movesync-activityd-ev545
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev545)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev545))
        (tracepointer ev546)
    )
)

(:action movesync-activityd-ev550
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev550)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev550))
        (tracepointer ev551)
    )
)

(:action movesync-activityd-ev563
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev563)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev563))
        (tracepointer ev564)
    )
)

(:action movesync-activityd-ev564
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev564)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev564))
        (tracepointer ev565)
    )
)

(:action movesync-activityd-ev567
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev567)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev567))
        (tracepointer ev568)
    )
)

(:action moveinthemodel-activityd
    :parameters ()
    :precondition
    (token t965)
    :effect
    (and
        (not (allowed))
        (not (token t965))
        (token t967)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityr-ev149
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev149)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev149))
        (tracepointer ev150)
    )
)

(:action movesync-activityr-ev160
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev160)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev160))
        (tracepointer ev161)
    )
)

(:action movesync-activityr-ev163
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev163)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev163))
        (tracepointer ev164)
    )
)

(:action movesync-activityr-ev180
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev180)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev180))
        (tracepointer ev181)
    )
)

(:action movesync-activityr-ev440
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev440)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev440))
        (tracepointer ev441)
    )
)

(:action movesync-activityr-ev469
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev469)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev469))
        (tracepointer ev470)
    )
)

(:action moveinthemodel-activityr
    :parameters ()
    :precondition
    (token t952)
    :effect
    (and
        (not (allowed))
        (not (token t952))
        (token t953)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityk-ev51
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev51)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev51))
        (tracepointer ev52)
    )
)

(:action movesync-activityk-ev72
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev72)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev72))
        (tracepointer ev73)
    )
)

(:action movesync-activityk-ev92
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev92)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev92))
        (tracepointer ev93)
    )
)

(:action movesync-activityk-ev139
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev139)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev139))
        (tracepointer ev140)
    )
)

(:action movesync-activityk-ev215
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev215)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev215))
        (tracepointer ev216)
    )
)

(:action movesync-activityk-ev278
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev278)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev278))
        (tracepointer ev279)
    )
)

(:action movesync-activityk-ev284
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev284)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev284))
        (tracepointer ev285)
    )
)

(:action movesync-activityk-ev293
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev293)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev293))
        (tracepointer ev294)
    )
)

(:action movesync-activityk-ev353
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev353)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev353))
        (tracepointer ev354)
    )
)

(:action movesync-activityk-ev359
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev359)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev359))
        (tracepointer ev360)
    )
)

(:action movesync-activityk-ev381
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev381)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev381))
        (tracepointer ev382)
    )
)

(:action movesync-activityk-ev399
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev399)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev399))
        (tracepointer ev400)
    )
)

(:action movesync-activityk-ev432
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev432)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev432))
        (tracepointer ev433)
    )
)

(:action movesync-activityk-ev446
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev446)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev446))
        (tracepointer ev447)
    )
)

(:action movesync-activityk-ev450
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev450)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev450))
        (tracepointer ev451)
    )
)

(:action movesync-activityk-ev452
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev452)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev452))
        (tracepointer ev453)
    )
)

(:action movesync-activityk-ev454
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev454)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev454))
        (tracepointer ev455)
    )
)

(:action movesync-activityk-ev492
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev492)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev492))
        (tracepointer ev493)
    )
)

(:action movesync-activityk-ev529
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev529)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev529))
        (tracepointer ev530)
    )
)

(:action movesync-activityk-ev554
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev554)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev554))
        (tracepointer ev555)
    )
)

(:action moveinthemodel-activityk
    :parameters ()
    :precondition
    (token t968)
    :effect
    (and
        (not (allowed))
        (not (token t968))
        (token t969)
        (increase (total-cost) 1)
    )
)

(:action movesync-activityj-ev57
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev57)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev57))
        (tracepointer ev58)
    )
)

(:action movesync-activityj-ev75
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev75)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev75))
        (tracepointer ev76)
    )
)

(:action movesync-activityj-ev100
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev100)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev100))
        (tracepointer ev101)
    )
)

(:action movesync-activityj-ev110
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev110)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev110))
        (tracepointer ev111)
    )
)

(:action movesync-activityj-ev133
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev133)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev133))
        (tracepointer ev134)
    )
)

(:action movesync-activityj-ev155
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev155)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev155))
        (tracepointer ev156)
    )
)

(:action movesync-activityj-ev194
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev194)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev194))
        (tracepointer ev195)
    )
)

(:action movesync-activityj-ev270
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev270)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev270))
        (tracepointer ev271)
    )
)

(:action movesync-activityj-ev292
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev292)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev292))
        (tracepointer ev293)
    )
)

(:action movesync-activityj-ev299
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev299)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev299))
        (tracepointer ev300)
    )
)

(:action movesync-activityj-ev316
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev316)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev316))
        (tracepointer ev317)
    )
)

(:action movesync-activityj-ev338
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev338)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev338))
        (tracepointer ev339)
    )
)

(:action movesync-activityj-ev368
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev368)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev368))
        (tracepointer ev369)
    )
)

(:action movesync-activityj-ev397
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev397)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev397))
        (tracepointer ev398)
    )
)

(:action movesync-activityj-ev402
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev402)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev402))
        (tracepointer ev403)
    )
)

(:action movesync-activityj-ev491
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev491)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev491))
        (tracepointer ev492)
    )
)

(:action movesync-activityj-ev514
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev514)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev514))
        (tracepointer ev515)
    )
)

(:action movesync-activityj-ev530
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev530)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev530))
        (tracepointer ev531)
    )
)

(:action movesync-activityj-ev535
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev535)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev535))
        (tracepointer ev536)
    )
)

(:action movesync-activityj-ev569
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev569)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev569))
        (tracepointer ev570)
    )
)

(:action moveinthemodel-activityj
    :parameters ()
    :precondition
    (token t973)
    :effect
    (and
        (not (allowed))
        (not (token t973))
        (token t954)
        (increase (total-cost) 1)
    )
)

(:action movesync-activitye-ev3
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev3)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev3))
        (tracepointer ev4)
    )
)

(:action movesync-activitye-ev12
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev12)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev12))
        (tracepointer ev13)
    )
)

(:action movesync-activitye-ev13
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev13)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev13))
        (tracepointer ev14)
    )
)

(:action movesync-activitye-ev18
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev18)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev18))
        (tracepointer ev19)
    )
)

(:action movesync-activitye-ev21
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev21)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev21))
        (tracepointer ev22)
    )
)

(:action movesync-activitye-ev26
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev26)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev26))
        (tracepointer ev27)
    )
)

(:action movesync-activitye-ev38
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev38)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev38))
        (tracepointer ev39)
    )
)

(:action movesync-activitye-ev50
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev50)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev50))
        (tracepointer ev51)
    )
)

(:action movesync-activitye-ev64
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev64)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev64))
        (tracepointer ev65)
    )
)

(:action movesync-activitye-ev65
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev65)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev65))
        (tracepointer ev66)
    )
)

(:action movesync-activitye-ev78
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev78)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev78))
        (tracepointer ev79)
    )
)

(:action movesync-activitye-ev94
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev94)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev94))
        (tracepointer ev95)
    )
)

(:action movesync-activitye-ev96
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev96)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev96))
        (tracepointer ev97)
    )
)

(:action movesync-activitye-ev102
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev102)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev102))
        (tracepointer ev103)
    )
)

(:action movesync-activitye-ev106
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev106)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev106))
        (tracepointer ev107)
    )
)

(:action movesync-activitye-ev119
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev119)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev119))
        (tracepointer ev120)
    )
)

(:action movesync-activitye-ev126
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev126)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev126))
        (tracepointer ev127)
    )
)

(:action movesync-activitye-ev134
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev134)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev134))
        (tracepointer ev135)
    )
)

(:action movesync-activitye-ev136
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev136)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev136))
        (tracepointer ev137)
    )
)

(:action movesync-activitye-ev148
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev148)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev148))
        (tracepointer ev149)
    )
)

(:action movesync-activitye-ev161
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev161)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev161))
        (tracepointer ev162)
    )
)

(:action movesync-activitye-ev170
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev170)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev170))
        (tracepointer ev171)
    )
)

(:action movesync-activitye-ev172
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev172)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev172))
        (tracepointer ev173)
    )
)

(:action movesync-activitye-ev197
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev197)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev197))
        (tracepointer ev198)
    )
)

(:action movesync-activitye-ev221
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev221)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev221))
        (tracepointer ev222)
    )
)

(:action movesync-activitye-ev223
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev223)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev223))
        (tracepointer ev224)
    )
)

(:action movesync-activitye-ev226
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev226)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev226))
        (tracepointer ev227)
    )
)

(:action movesync-activitye-ev227
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev227)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev227))
        (tracepointer ev228)
    )
)

(:action movesync-activitye-ev235
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev235)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev235))
        (tracepointer ev236)
    )
)

(:action movesync-activitye-ev240
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev240)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev240))
        (tracepointer ev241)
    )
)

(:action movesync-activitye-ev241
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev241)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev241))
        (tracepointer ev242)
    )
)

(:action movesync-activitye-ev255
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev255)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev255))
        (tracepointer ev256)
    )
)

(:action movesync-activitye-ev256
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev256)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev256))
        (tracepointer ev257)
    )
)

(:action movesync-activitye-ev305
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev305)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev305))
        (tracepointer ev306)
    )
)

(:action movesync-activitye-ev323
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev323)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev323))
        (tracepointer ev324)
    )
)

(:action movesync-activitye-ev324
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev324)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev324))
        (tracepointer ev325)
    )
)

(:action movesync-activitye-ev345
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev345)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev345))
        (tracepointer ev346)
    )
)

(:action movesync-activitye-ev376
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev376)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev376))
        (tracepointer ev377)
    )
)

(:action movesync-activitye-ev379
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev379)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev379))
        (tracepointer ev380)
    )
)

(:action movesync-activitye-ev385
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev385)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev385))
        (tracepointer ev386)
    )
)

(:action movesync-activitye-ev386
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev386)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev386))
        (tracepointer ev387)
    )
)

(:action movesync-activitye-ev409
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev409)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev409))
        (tracepointer ev410)
    )
)

(:action movesync-activitye-ev410
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev410)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev410))
        (tracepointer ev411)
    )
)

(:action movesync-activitye-ev420
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev420)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev420))
        (tracepointer ev421)
    )
)

(:action movesync-activitye-ev423
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev423)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev423))
        (tracepointer ev424)
    )
)

(:action movesync-activitye-ev448
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev448)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev448))
        (tracepointer ev449)
    )
)

(:action movesync-activitye-ev462
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev462)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev462))
        (tracepointer ev463)
    )
)

(:action movesync-activitye-ev478
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev478)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev478))
        (tracepointer ev479)
    )
)

(:action movesync-activitye-ev482
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev482)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev482))
        (tracepointer ev483)
    )
)

(:action movesync-activitye-ev488
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev488)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev488))
        (tracepointer ev489)
    )
)

(:action movesync-activitye-ev494
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev494)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev494))
        (tracepointer ev495)
    )
)

(:action movesync-activitye-ev495
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev495)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev495))
        (tracepointer ev496)
    )
)

(:action movesync-activitye-ev502
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev502)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev502))
        (tracepointer ev503)
    )
)

(:action movesync-activitye-ev506
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev506)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev506))
        (tracepointer ev507)
    )
)

(:action movesync-activitye-ev521
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev521)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev521))
        (tracepointer ev522)
    )
)

(:action movesync-activitye-ev541
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev541)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev541))
        (tracepointer ev542)
    )
)

(:action movesync-activitye-ev543
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev543)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev543))
        (tracepointer ev544)
    )
)

(:action movesync-activitye-ev559
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev559)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev559))
        (tracepointer ev560)
    )
)

(:action movesync-activitye-ev562
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev562)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev562))
        (tracepointer ev563)
    )
)

(:action moveinthemodel-activitye
    :parameters ()
    :precondition
    (token t967)
    :effect
    (and
        (not (allowed))
        (not (token t967))
        (token t966)
        (increase (total-cost) 1)
    )
)

(:action moveinthemodel-generatedinv3
    :parameters ()
    :precondition
    (and
        (token t962)
        (token t959)
        (token t954)
        (token t957)
    )
    :effect
    (and
        (not (allowed))
        (not (token t962))
        (not (token t959))
        (not (token t954))
        (not (token t957))
        (token t964)
        (increase (total-cost) 0)
    )
)

(:action moveinthelog-activitya-ev1-ev2
    :parameters ()
    :precondition
    (and
        (tracepointer ev1)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev1))
        (tracepointer ev2)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev2-ev3
    :parameters ()
    :precondition
    (and
        (tracepointer ev2)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev2))
        (tracepointer ev3)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev3-ev4
    :parameters ()
    :precondition
    (and
        (tracepointer ev3)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev3))
        (tracepointer ev4)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev4-ev5
    :parameters ()
    :precondition
    (and
        (tracepointer ev4)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev4))
        (tracepointer ev5)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev5-ev6
    :parameters ()
    :precondition
    (and
        (tracepointer ev5)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev5))
        (tracepointer ev6)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev6-ev7
    :parameters ()
    :precondition
    (and
        (tracepointer ev6)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev6))
        (tracepointer ev7)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev7-ev8
    :parameters ()
    :precondition
    (and
        (tracepointer ev7)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev7))
        (tracepointer ev8)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev8-ev9
    :parameters ()
    :precondition
    (and
        (tracepointer ev8)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev8))
        (tracepointer ev9)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev9-ev10
    :parameters ()
    :precondition
    (and
        (tracepointer ev9)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev9))
        (tracepointer ev10)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev10-ev11
    :parameters ()
    :precondition
    (and
        (tracepointer ev10)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev10))
        (tracepointer ev11)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev11-ev12
    :parameters ()
    :precondition
    (and
        (tracepointer ev11)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev11))
        (tracepointer ev12)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev12-ev13
    :parameters ()
    :precondition
    (and
        (tracepointer ev12)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev12))
        (tracepointer ev13)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev13-ev14
    :parameters ()
    :precondition
    (and
        (tracepointer ev13)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev13))
        (tracepointer ev14)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev14-ev15
    :parameters ()
    :precondition
    (and
        (tracepointer ev14)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev14))
        (tracepointer ev15)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev15-ev16
    :parameters ()
    :precondition
    (and
        (tracepointer ev15)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev15))
        (tracepointer ev16)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev16-ev17
    :parameters ()
    :precondition
    (and
        (tracepointer ev16)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev16))
        (tracepointer ev17)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev17-ev18
    :parameters ()
    :precondition
    (and
        (tracepointer ev17)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev17))
        (tracepointer ev18)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev18-ev19
    :parameters ()
    :precondition
    (and
        (tracepointer ev18)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev18))
        (tracepointer ev19)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev19-ev20
    :parameters ()
    :precondition
    (and
        (tracepointer ev19)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev19))
        (tracepointer ev20)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev20-ev21
    :parameters ()
    :precondition
    (and
        (tracepointer ev20)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev20))
        (tracepointer ev21)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev21-ev22
    :parameters ()
    :precondition
    (and
        (tracepointer ev21)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev21))
        (tracepointer ev22)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev22-ev23
    :parameters ()
    :precondition
    (and
        (tracepointer ev22)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev22))
        (tracepointer ev23)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev23-ev24
    :parameters ()
    :precondition
    (and
        (tracepointer ev23)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev23))
        (tracepointer ev24)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev24-ev25
    :parameters ()
    :precondition
    (and
        (tracepointer ev24)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev24))
        (tracepointer ev25)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev25-ev26
    :parameters ()
    :precondition
    (and
        (tracepointer ev25)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev25))
        (tracepointer ev26)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev26-ev27
    :parameters ()
    :precondition
    (and
        (tracepointer ev26)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev26))
        (tracepointer ev27)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev27-ev28
    :parameters ()
    :precondition
    (and
        (tracepointer ev27)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev27))
        (tracepointer ev28)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev28-ev29
    :parameters ()
    :precondition
    (and
        (tracepointer ev28)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev28))
        (tracepointer ev29)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev29-ev30
    :parameters ()
    :precondition
    (and
        (tracepointer ev29)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev29))
        (tracepointer ev30)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev30-ev31
    :parameters ()
    :precondition
    (and
        (tracepointer ev30)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev30))
        (tracepointer ev31)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev31-ev32
    :parameters ()
    :precondition
    (and
        (tracepointer ev31)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev31))
        (tracepointer ev32)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev32-ev33
    :parameters ()
    :precondition
    (and
        (tracepointer ev32)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev32))
        (tracepointer ev33)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev33-ev34
    :parameters ()
    :precondition
    (and
        (tracepointer ev33)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev33))
        (tracepointer ev34)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev34-ev35
    :parameters ()
    :precondition
    (and
        (tracepointer ev34)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev34))
        (tracepointer ev35)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev35-ev36
    :parameters ()
    :precondition
    (and
        (tracepointer ev35)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev35))
        (tracepointer ev36)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev36-ev37
    :parameters ()
    :precondition
    (and
        (tracepointer ev36)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev36))
        (tracepointer ev37)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev37-ev38
    :parameters ()
    :precondition
    (and
        (tracepointer ev37)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev37))
        (tracepointer ev38)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev38-ev39
    :parameters ()
    :precondition
    (and
        (tracepointer ev38)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev38))
        (tracepointer ev39)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev39-ev40
    :parameters ()
    :precondition
    (and
        (tracepointer ev39)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev39))
        (tracepointer ev40)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev40-ev41
    :parameters ()
    :precondition
    (and
        (tracepointer ev40)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev40))
        (tracepointer ev41)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev41-ev42
    :parameters ()
    :precondition
    (and
        (tracepointer ev41)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev41))
        (tracepointer ev42)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev42-ev43
    :parameters ()
    :precondition
    (and
        (tracepointer ev42)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev42))
        (tracepointer ev43)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev43-ev44
    :parameters ()
    :precondition
    (and
        (tracepointer ev43)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev43))
        (tracepointer ev44)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev44-ev45
    :parameters ()
    :precondition
    (and
        (tracepointer ev44)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev44))
        (tracepointer ev45)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev45-ev46
    :parameters ()
    :precondition
    (and
        (tracepointer ev45)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev45))
        (tracepointer ev46)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev46-ev47
    :parameters ()
    :precondition
    (and
        (tracepointer ev46)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev46))
        (tracepointer ev47)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev47-ev48
    :parameters ()
    :precondition
    (and
        (tracepointer ev47)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev47))
        (tracepointer ev48)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityq-ev48-ev49
    :parameters ()
    :precondition
    (and
        (tracepointer ev48)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev48))
        (tracepointer ev49)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev49-ev50
    :parameters ()
    :precondition
    (and
        (tracepointer ev49)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev49))
        (tracepointer ev50)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev50-ev51
    :parameters ()
    :precondition
    (and
        (tracepointer ev50)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev50))
        (tracepointer ev51)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev51-ev52
    :parameters ()
    :precondition
    (and
        (tracepointer ev51)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev51))
        (tracepointer ev52)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev52-ev53
    :parameters ()
    :precondition
    (and
        (tracepointer ev52)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev52))
        (tracepointer ev53)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev53-ev54
    :parameters ()
    :precondition
    (and
        (tracepointer ev53)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev53))
        (tracepointer ev54)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev54-ev55
    :parameters ()
    :precondition
    (and
        (tracepointer ev54)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev54))
        (tracepointer ev55)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev55-ev56
    :parameters ()
    :precondition
    (and
        (tracepointer ev55)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev55))
        (tracepointer ev56)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev56-ev57
    :parameters ()
    :precondition
    (and
        (tracepointer ev56)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev56))
        (tracepointer ev57)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev57-ev58
    :parameters ()
    :precondition
    (and
        (tracepointer ev57)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev57))
        (tracepointer ev58)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev58-ev59
    :parameters ()
    :precondition
    (and
        (tracepointer ev58)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev58))
        (tracepointer ev59)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev59-ev60
    :parameters ()
    :precondition
    (and
        (tracepointer ev59)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev59))
        (tracepointer ev60)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityq-ev60-ev61
    :parameters ()
    :precondition
    (and
        (tracepointer ev60)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev60))
        (tracepointer ev61)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev61-ev62
    :parameters ()
    :precondition
    (and
        (tracepointer ev61)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev61))
        (tracepointer ev62)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev62-ev63
    :parameters ()
    :precondition
    (and
        (tracepointer ev62)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev62))
        (tracepointer ev63)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev63-ev64
    :parameters ()
    :precondition
    (and
        (tracepointer ev63)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev63))
        (tracepointer ev64)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev64-ev65
    :parameters ()
    :precondition
    (and
        (tracepointer ev64)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev64))
        (tracepointer ev65)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev65-ev66
    :parameters ()
    :precondition
    (and
        (tracepointer ev65)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev65))
        (tracepointer ev66)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev66-ev67
    :parameters ()
    :precondition
    (and
        (tracepointer ev66)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev66))
        (tracepointer ev67)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev67-ev68
    :parameters ()
    :precondition
    (and
        (tracepointer ev67)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev67))
        (tracepointer ev68)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev68-ev69
    :parameters ()
    :precondition
    (and
        (tracepointer ev68)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev68))
        (tracepointer ev69)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev69-ev70
    :parameters ()
    :precondition
    (and
        (tracepointer ev69)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev69))
        (tracepointer ev70)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev70-ev71
    :parameters ()
    :precondition
    (and
        (tracepointer ev70)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev70))
        (tracepointer ev71)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev71-ev72
    :parameters ()
    :precondition
    (and
        (tracepointer ev71)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev71))
        (tracepointer ev72)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev72-ev73
    :parameters ()
    :precondition
    (and
        (tracepointer ev72)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev72))
        (tracepointer ev73)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev73-ev74
    :parameters ()
    :precondition
    (and
        (tracepointer ev73)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev73))
        (tracepointer ev74)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev74-ev75
    :parameters ()
    :precondition
    (and
        (tracepointer ev74)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev74))
        (tracepointer ev75)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev75-ev76
    :parameters ()
    :precondition
    (and
        (tracepointer ev75)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev75))
        (tracepointer ev76)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev76-ev77
    :parameters ()
    :precondition
    (and
        (tracepointer ev76)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev76))
        (tracepointer ev77)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev77-ev78
    :parameters ()
    :precondition
    (and
        (tracepointer ev77)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev77))
        (tracepointer ev78)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev78-ev79
    :parameters ()
    :precondition
    (and
        (tracepointer ev78)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev78))
        (tracepointer ev79)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev79-ev80
    :parameters ()
    :precondition
    (and
        (tracepointer ev79)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev79))
        (tracepointer ev80)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev80-ev81
    :parameters ()
    :precondition
    (and
        (tracepointer ev80)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev80))
        (tracepointer ev81)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev81-ev82
    :parameters ()
    :precondition
    (and
        (tracepointer ev81)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev81))
        (tracepointer ev82)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev82-ev83
    :parameters ()
    :precondition
    (and
        (tracepointer ev82)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev82))
        (tracepointer ev83)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev83-ev84
    :parameters ()
    :precondition
    (and
        (tracepointer ev83)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev83))
        (tracepointer ev84)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev84-ev85
    :parameters ()
    :precondition
    (and
        (tracepointer ev84)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev84))
        (tracepointer ev85)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev85-ev86
    :parameters ()
    :precondition
    (and
        (tracepointer ev85)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev85))
        (tracepointer ev86)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev86-ev87
    :parameters ()
    :precondition
    (and
        (tracepointer ev86)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev86))
        (tracepointer ev87)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev87-ev88
    :parameters ()
    :precondition
    (and
        (tracepointer ev87)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev87))
        (tracepointer ev88)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev88-ev89
    :parameters ()
    :precondition
    (and
        (tracepointer ev88)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev88))
        (tracepointer ev89)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev89-ev90
    :parameters ()
    :precondition
    (and
        (tracepointer ev89)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev89))
        (tracepointer ev90)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev90-ev91
    :parameters ()
    :precondition
    (and
        (tracepointer ev90)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev90))
        (tracepointer ev91)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev91-ev92
    :parameters ()
    :precondition
    (and
        (tracepointer ev91)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev91))
        (tracepointer ev92)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev92-ev93
    :parameters ()
    :precondition
    (and
        (tracepointer ev92)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev92))
        (tracepointer ev93)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev93-ev94
    :parameters ()
    :precondition
    (and
        (tracepointer ev93)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev93))
        (tracepointer ev94)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev94-ev95
    :parameters ()
    :precondition
    (and
        (tracepointer ev94)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev94))
        (tracepointer ev95)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev95-ev96
    :parameters ()
    :precondition
    (and
        (tracepointer ev95)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev95))
        (tracepointer ev96)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev96-ev97
    :parameters ()
    :precondition
    (and
        (tracepointer ev96)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev96))
        (tracepointer ev97)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev97-ev98
    :parameters ()
    :precondition
    (and
        (tracepointer ev97)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev97))
        (tracepointer ev98)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev98-ev99
    :parameters ()
    :precondition
    (and
        (tracepointer ev98)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev98))
        (tracepointer ev99)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev99-ev100
    :parameters ()
    :precondition
    (and
        (tracepointer ev99)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev99))
        (tracepointer ev100)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev100-ev101
    :parameters ()
    :precondition
    (and
        (tracepointer ev100)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev100))
        (tracepointer ev101)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev101-ev102
    :parameters ()
    :precondition
    (and
        (tracepointer ev101)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev101))
        (tracepointer ev102)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev102-ev103
    :parameters ()
    :precondition
    (and
        (tracepointer ev102)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev102))
        (tracepointer ev103)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev103-ev104
    :parameters ()
    :precondition
    (and
        (tracepointer ev103)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev103))
        (tracepointer ev104)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev104-ev105
    :parameters ()
    :precondition
    (and
        (tracepointer ev104)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev104))
        (tracepointer ev105)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev105-ev106
    :parameters ()
    :precondition
    (and
        (tracepointer ev105)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev105))
        (tracepointer ev106)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev106-ev107
    :parameters ()
    :precondition
    (and
        (tracepointer ev106)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev106))
        (tracepointer ev107)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev107-ev108
    :parameters ()
    :precondition
    (and
        (tracepointer ev107)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev107))
        (tracepointer ev108)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev108-ev109
    :parameters ()
    :precondition
    (and
        (tracepointer ev108)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev108))
        (tracepointer ev109)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev109-ev110
    :parameters ()
    :precondition
    (and
        (tracepointer ev109)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev109))
        (tracepointer ev110)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev110-ev111
    :parameters ()
    :precondition
    (and
        (tracepointer ev110)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev110))
        (tracepointer ev111)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev111-ev112
    :parameters ()
    :precondition
    (and
        (tracepointer ev111)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev111))
        (tracepointer ev112)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev112-ev113
    :parameters ()
    :precondition
    (and
        (tracepointer ev112)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev112))
        (tracepointer ev113)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev113-ev114
    :parameters ()
    :precondition
    (and
        (tracepointer ev113)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev113))
        (tracepointer ev114)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev114-ev115
    :parameters ()
    :precondition
    (and
        (tracepointer ev114)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev114))
        (tracepointer ev115)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev115-ev116
    :parameters ()
    :precondition
    (and
        (tracepointer ev115)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev115))
        (tracepointer ev116)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev116-ev117
    :parameters ()
    :precondition
    (and
        (tracepointer ev116)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev116))
        (tracepointer ev117)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev117-ev118
    :parameters ()
    :precondition
    (and
        (tracepointer ev117)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev117))
        (tracepointer ev118)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev118-ev119
    :parameters ()
    :precondition
    (and
        (tracepointer ev118)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev118))
        (tracepointer ev119)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev119-ev120
    :parameters ()
    :precondition
    (and
        (tracepointer ev119)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev119))
        (tracepointer ev120)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev120-ev121
    :parameters ()
    :precondition
    (and
        (tracepointer ev120)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev120))
        (tracepointer ev121)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev121-ev122
    :parameters ()
    :precondition
    (and
        (tracepointer ev121)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev121))
        (tracepointer ev122)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev122-ev123
    :parameters ()
    :precondition
    (and
        (tracepointer ev122)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev122))
        (tracepointer ev123)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev123-ev124
    :parameters ()
    :precondition
    (and
        (tracepointer ev123)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev123))
        (tracepointer ev124)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev124-ev125
    :parameters ()
    :precondition
    (and
        (tracepointer ev124)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev124))
        (tracepointer ev125)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev125-ev126
    :parameters ()
    :precondition
    (and
        (tracepointer ev125)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev125))
        (tracepointer ev126)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev126-ev127
    :parameters ()
    :precondition
    (and
        (tracepointer ev126)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev126))
        (tracepointer ev127)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev127-ev128
    :parameters ()
    :precondition
    (and
        (tracepointer ev127)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev127))
        (tracepointer ev128)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev128-ev129
    :parameters ()
    :precondition
    (and
        (tracepointer ev128)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev128))
        (tracepointer ev129)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev129-ev130
    :parameters ()
    :precondition
    (and
        (tracepointer ev129)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev129))
        (tracepointer ev130)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev130-ev131
    :parameters ()
    :precondition
    (and
        (tracepointer ev130)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev130))
        (tracepointer ev131)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev131-ev132
    :parameters ()
    :precondition
    (and
        (tracepointer ev131)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev131))
        (tracepointer ev132)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev132-ev133
    :parameters ()
    :precondition
    (and
        (tracepointer ev132)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev132))
        (tracepointer ev133)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev133-ev134
    :parameters ()
    :precondition
    (and
        (tracepointer ev133)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev133))
        (tracepointer ev134)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev134-ev135
    :parameters ()
    :precondition
    (and
        (tracepointer ev134)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev134))
        (tracepointer ev135)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev135-ev136
    :parameters ()
    :precondition
    (and
        (tracepointer ev135)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev135))
        (tracepointer ev136)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev136-ev137
    :parameters ()
    :precondition
    (and
        (tracepointer ev136)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev136))
        (tracepointer ev137)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev137-ev138
    :parameters ()
    :precondition
    (and
        (tracepointer ev137)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev137))
        (tracepointer ev138)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev138-ev139
    :parameters ()
    :precondition
    (and
        (tracepointer ev138)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev138))
        (tracepointer ev139)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev139-ev140
    :parameters ()
    :precondition
    (and
        (tracepointer ev139)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev139))
        (tracepointer ev140)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev140-ev141
    :parameters ()
    :precondition
    (and
        (tracepointer ev140)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev140))
        (tracepointer ev141)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev141-ev142
    :parameters ()
    :precondition
    (and
        (tracepointer ev141)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev141))
        (tracepointer ev142)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev142-ev143
    :parameters ()
    :precondition
    (and
        (tracepointer ev142)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev142))
        (tracepointer ev143)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev143-ev144
    :parameters ()
    :precondition
    (and
        (tracepointer ev143)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev143))
        (tracepointer ev144)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev144-ev145
    :parameters ()
    :precondition
    (and
        (tracepointer ev144)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev144))
        (tracepointer ev145)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev145-ev146
    :parameters ()
    :precondition
    (and
        (tracepointer ev145)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev145))
        (tracepointer ev146)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev146-ev147
    :parameters ()
    :precondition
    (and
        (tracepointer ev146)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev146))
        (tracepointer ev147)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev147-ev148
    :parameters ()
    :precondition
    (and
        (tracepointer ev147)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev147))
        (tracepointer ev148)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev148-ev149
    :parameters ()
    :precondition
    (and
        (tracepointer ev148)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev148))
        (tracepointer ev149)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityr-ev149-ev150
    :parameters ()
    :precondition
    (and
        (tracepointer ev149)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev149))
        (tracepointer ev150)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev150-ev151
    :parameters ()
    :precondition
    (and
        (tracepointer ev150)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev150))
        (tracepointer ev151)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev151-ev152
    :parameters ()
    :precondition
    (and
        (tracepointer ev151)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev151))
        (tracepointer ev152)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev152-ev153
    :parameters ()
    :precondition
    (and
        (tracepointer ev152)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev152))
        (tracepointer ev153)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev153-ev154
    :parameters ()
    :precondition
    (and
        (tracepointer ev153)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev153))
        (tracepointer ev154)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev154-ev155
    :parameters ()
    :precondition
    (and
        (tracepointer ev154)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev154))
        (tracepointer ev155)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev155-ev156
    :parameters ()
    :precondition
    (and
        (tracepointer ev155)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev155))
        (tracepointer ev156)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev156-ev157
    :parameters ()
    :precondition
    (and
        (tracepointer ev156)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev156))
        (tracepointer ev157)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev157-ev158
    :parameters ()
    :precondition
    (and
        (tracepointer ev157)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev157))
        (tracepointer ev158)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev158-ev159
    :parameters ()
    :precondition
    (and
        (tracepointer ev158)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev158))
        (tracepointer ev159)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev159-ev160
    :parameters ()
    :precondition
    (and
        (tracepointer ev159)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev159))
        (tracepointer ev160)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityr-ev160-ev161
    :parameters ()
    :precondition
    (and
        (tracepointer ev160)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev160))
        (tracepointer ev161)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev161-ev162
    :parameters ()
    :precondition
    (and
        (tracepointer ev161)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev161))
        (tracepointer ev162)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev162-ev163
    :parameters ()
    :precondition
    (and
        (tracepointer ev162)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev162))
        (tracepointer ev163)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityr-ev163-ev164
    :parameters ()
    :precondition
    (and
        (tracepointer ev163)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev163))
        (tracepointer ev164)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev164-ev165
    :parameters ()
    :precondition
    (and
        (tracepointer ev164)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev164))
        (tracepointer ev165)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev165-ev166
    :parameters ()
    :precondition
    (and
        (tracepointer ev165)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev165))
        (tracepointer ev166)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev166-ev167
    :parameters ()
    :precondition
    (and
        (tracepointer ev166)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev166))
        (tracepointer ev167)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityq-ev167-ev168
    :parameters ()
    :precondition
    (and
        (tracepointer ev167)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev167))
        (tracepointer ev168)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev168-ev169
    :parameters ()
    :precondition
    (and
        (tracepointer ev168)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev168))
        (tracepointer ev169)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev169-ev170
    :parameters ()
    :precondition
    (and
        (tracepointer ev169)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev169))
        (tracepointer ev170)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev170-ev171
    :parameters ()
    :precondition
    (and
        (tracepointer ev170)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev170))
        (tracepointer ev171)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev171-ev172
    :parameters ()
    :precondition
    (and
        (tracepointer ev171)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev171))
        (tracepointer ev172)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev172-ev173
    :parameters ()
    :precondition
    (and
        (tracepointer ev172)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev172))
        (tracepointer ev173)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev173-ev174
    :parameters ()
    :precondition
    (and
        (tracepointer ev173)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev173))
        (tracepointer ev174)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev174-ev175
    :parameters ()
    :precondition
    (and
        (tracepointer ev174)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev174))
        (tracepointer ev175)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev175-ev176
    :parameters ()
    :precondition
    (and
        (tracepointer ev175)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev175))
        (tracepointer ev176)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev176-ev177
    :parameters ()
    :precondition
    (and
        (tracepointer ev176)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev176))
        (tracepointer ev177)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev177-ev178
    :parameters ()
    :precondition
    (and
        (tracepointer ev177)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev177))
        (tracepointer ev178)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev178-ev179
    :parameters ()
    :precondition
    (and
        (tracepointer ev178)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev178))
        (tracepointer ev179)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev179-ev180
    :parameters ()
    :precondition
    (and
        (tracepointer ev179)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev179))
        (tracepointer ev180)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityr-ev180-ev181
    :parameters ()
    :precondition
    (and
        (tracepointer ev180)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev180))
        (tracepointer ev181)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev181-ev182
    :parameters ()
    :precondition
    (and
        (tracepointer ev181)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev181))
        (tracepointer ev182)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev182-ev183
    :parameters ()
    :precondition
    (and
        (tracepointer ev182)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev182))
        (tracepointer ev183)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev183-ev184
    :parameters ()
    :precondition
    (and
        (tracepointer ev183)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev183))
        (tracepointer ev184)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev184-ev185
    :parameters ()
    :precondition
    (and
        (tracepointer ev184)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev184))
        (tracepointer ev185)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev185-ev186
    :parameters ()
    :precondition
    (and
        (tracepointer ev185)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev185))
        (tracepointer ev186)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev186-ev187
    :parameters ()
    :precondition
    (and
        (tracepointer ev186)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev186))
        (tracepointer ev187)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev187-ev188
    :parameters ()
    :precondition
    (and
        (tracepointer ev187)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev187))
        (tracepointer ev188)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev188-ev189
    :parameters ()
    :precondition
    (and
        (tracepointer ev188)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev188))
        (tracepointer ev189)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev189-ev190
    :parameters ()
    :precondition
    (and
        (tracepointer ev189)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev189))
        (tracepointer ev190)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev190-ev191
    :parameters ()
    :precondition
    (and
        (tracepointer ev190)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev190))
        (tracepointer ev191)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev191-ev192
    :parameters ()
    :precondition
    (and
        (tracepointer ev191)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev191))
        (tracepointer ev192)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev192-ev193
    :parameters ()
    :precondition
    (and
        (tracepointer ev192)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev192))
        (tracepointer ev193)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev193-ev194
    :parameters ()
    :precondition
    (and
        (tracepointer ev193)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev193))
        (tracepointer ev194)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev194-ev195
    :parameters ()
    :precondition
    (and
        (tracepointer ev194)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev194))
        (tracepointer ev195)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev195-ev196
    :parameters ()
    :precondition
    (and
        (tracepointer ev195)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev195))
        (tracepointer ev196)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev196-ev197
    :parameters ()
    :precondition
    (and
        (tracepointer ev196)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev196))
        (tracepointer ev197)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev197-ev198
    :parameters ()
    :precondition
    (and
        (tracepointer ev197)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev197))
        (tracepointer ev198)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev198-ev199
    :parameters ()
    :precondition
    (and
        (tracepointer ev198)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev198))
        (tracepointer ev199)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev199-ev200
    :parameters ()
    :precondition
    (and
        (tracepointer ev199)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev199))
        (tracepointer ev200)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityq-ev200-ev201
    :parameters ()
    :precondition
    (and
        (tracepointer ev200)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev200))
        (tracepointer ev201)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev201-ev202
    :parameters ()
    :precondition
    (and
        (tracepointer ev201)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev201))
        (tracepointer ev202)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev202-ev203
    :parameters ()
    :precondition
    (and
        (tracepointer ev202)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev202))
        (tracepointer ev203)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev203-ev204
    :parameters ()
    :precondition
    (and
        (tracepointer ev203)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev203))
        (tracepointer ev204)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev204-ev205
    :parameters ()
    :precondition
    (and
        (tracepointer ev204)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev204))
        (tracepointer ev205)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev205-ev206
    :parameters ()
    :precondition
    (and
        (tracepointer ev205)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev205))
        (tracepointer ev206)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev206-ev207
    :parameters ()
    :precondition
    (and
        (tracepointer ev206)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev206))
        (tracepointer ev207)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev207-ev208
    :parameters ()
    :precondition
    (and
        (tracepointer ev207)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev207))
        (tracepointer ev208)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev208-ev209
    :parameters ()
    :precondition
    (and
        (tracepointer ev208)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev208))
        (tracepointer ev209)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev209-ev210
    :parameters ()
    :precondition
    (and
        (tracepointer ev209)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev209))
        (tracepointer ev210)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev210-ev211
    :parameters ()
    :precondition
    (and
        (tracepointer ev210)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev210))
        (tracepointer ev211)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev211-ev212
    :parameters ()
    :precondition
    (and
        (tracepointer ev211)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev211))
        (tracepointer ev212)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev212-ev213
    :parameters ()
    :precondition
    (and
        (tracepointer ev212)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev212))
        (tracepointer ev213)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev213-ev214
    :parameters ()
    :precondition
    (and
        (tracepointer ev213)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev213))
        (tracepointer ev214)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev214-ev215
    :parameters ()
    :precondition
    (and
        (tracepointer ev214)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev214))
        (tracepointer ev215)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev215-ev216
    :parameters ()
    :precondition
    (and
        (tracepointer ev215)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev215))
        (tracepointer ev216)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev216-ev217
    :parameters ()
    :precondition
    (and
        (tracepointer ev216)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev216))
        (tracepointer ev217)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev217-ev218
    :parameters ()
    :precondition
    (and
        (tracepointer ev217)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev217))
        (tracepointer ev218)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev218-ev219
    :parameters ()
    :precondition
    (and
        (tracepointer ev218)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev218))
        (tracepointer ev219)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev219-ev220
    :parameters ()
    :precondition
    (and
        (tracepointer ev219)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev219))
        (tracepointer ev220)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev220-ev221
    :parameters ()
    :precondition
    (and
        (tracepointer ev220)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev220))
        (tracepointer ev221)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev221-ev222
    :parameters ()
    :precondition
    (and
        (tracepointer ev221)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev221))
        (tracepointer ev222)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev222-ev223
    :parameters ()
    :precondition
    (and
        (tracepointer ev222)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev222))
        (tracepointer ev223)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev223-ev224
    :parameters ()
    :precondition
    (and
        (tracepointer ev223)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev223))
        (tracepointer ev224)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev224-ev225
    :parameters ()
    :precondition
    (and
        (tracepointer ev224)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev224))
        (tracepointer ev225)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev225-ev226
    :parameters ()
    :precondition
    (and
        (tracepointer ev225)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev225))
        (tracepointer ev226)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev226-ev227
    :parameters ()
    :precondition
    (and
        (tracepointer ev226)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev226))
        (tracepointer ev227)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev227-ev228
    :parameters ()
    :precondition
    (and
        (tracepointer ev227)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev227))
        (tracepointer ev228)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev228-ev229
    :parameters ()
    :precondition
    (and
        (tracepointer ev228)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev228))
        (tracepointer ev229)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev229-ev230
    :parameters ()
    :precondition
    (and
        (tracepointer ev229)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev229))
        (tracepointer ev230)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev230-ev231
    :parameters ()
    :precondition
    (and
        (tracepointer ev230)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev230))
        (tracepointer ev231)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev231-ev232
    :parameters ()
    :precondition
    (and
        (tracepointer ev231)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev231))
        (tracepointer ev232)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev232-ev233
    :parameters ()
    :precondition
    (and
        (tracepointer ev232)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev232))
        (tracepointer ev233)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev233-ev234
    :parameters ()
    :precondition
    (and
        (tracepointer ev233)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev233))
        (tracepointer ev234)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev234-ev235
    :parameters ()
    :precondition
    (and
        (tracepointer ev234)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev234))
        (tracepointer ev235)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev235-ev236
    :parameters ()
    :precondition
    (and
        (tracepointer ev235)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev235))
        (tracepointer ev236)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev236-ev237
    :parameters ()
    :precondition
    (and
        (tracepointer ev236)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev236))
        (tracepointer ev237)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev237-ev238
    :parameters ()
    :precondition
    (and
        (tracepointer ev237)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev237))
        (tracepointer ev238)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev238-ev239
    :parameters ()
    :precondition
    (and
        (tracepointer ev238)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev238))
        (tracepointer ev239)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev239-ev240
    :parameters ()
    :precondition
    (and
        (tracepointer ev239)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev239))
        (tracepointer ev240)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev240-ev241
    :parameters ()
    :precondition
    (and
        (tracepointer ev240)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev240))
        (tracepointer ev241)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev241-ev242
    :parameters ()
    :precondition
    (and
        (tracepointer ev241)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev241))
        (tracepointer ev242)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev242-ev243
    :parameters ()
    :precondition
    (and
        (tracepointer ev242)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev242))
        (tracepointer ev243)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev243-ev244
    :parameters ()
    :precondition
    (and
        (tracepointer ev243)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev243))
        (tracepointer ev244)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev244-ev245
    :parameters ()
    :precondition
    (and
        (tracepointer ev244)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev244))
        (tracepointer ev245)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev245-ev246
    :parameters ()
    :precondition
    (and
        (tracepointer ev245)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev245))
        (tracepointer ev246)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev246-ev247
    :parameters ()
    :precondition
    (and
        (tracepointer ev246)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev246))
        (tracepointer ev247)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev247-ev248
    :parameters ()
    :precondition
    (and
        (tracepointer ev247)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev247))
        (tracepointer ev248)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev248-ev249
    :parameters ()
    :precondition
    (and
        (tracepointer ev248)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev248))
        (tracepointer ev249)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev249-ev250
    :parameters ()
    :precondition
    (and
        (tracepointer ev249)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev249))
        (tracepointer ev250)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev250-ev251
    :parameters ()
    :precondition
    (and
        (tracepointer ev250)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev250))
        (tracepointer ev251)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev251-ev252
    :parameters ()
    :precondition
    (and
        (tracepointer ev251)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev251))
        (tracepointer ev252)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev252-ev253
    :parameters ()
    :precondition
    (and
        (tracepointer ev252)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev252))
        (tracepointer ev253)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev253-ev254
    :parameters ()
    :precondition
    (and
        (tracepointer ev253)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev253))
        (tracepointer ev254)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev254-ev255
    :parameters ()
    :precondition
    (and
        (tracepointer ev254)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev254))
        (tracepointer ev255)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev255-ev256
    :parameters ()
    :precondition
    (and
        (tracepointer ev255)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev255))
        (tracepointer ev256)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev256-ev257
    :parameters ()
    :precondition
    (and
        (tracepointer ev256)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev256))
        (tracepointer ev257)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev257-ev258
    :parameters ()
    :precondition
    (and
        (tracepointer ev257)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev257))
        (tracepointer ev258)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev258-ev259
    :parameters ()
    :precondition
    (and
        (tracepointer ev258)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev258))
        (tracepointer ev259)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev259-ev260
    :parameters ()
    :precondition
    (and
        (tracepointer ev259)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev259))
        (tracepointer ev260)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev260-ev261
    :parameters ()
    :precondition
    (and
        (tracepointer ev260)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev260))
        (tracepointer ev261)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev261-ev262
    :parameters ()
    :precondition
    (and
        (tracepointer ev261)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev261))
        (tracepointer ev262)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev262-ev263
    :parameters ()
    :precondition
    (and
        (tracepointer ev262)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev262))
        (tracepointer ev263)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev263-ev264
    :parameters ()
    :precondition
    (and
        (tracepointer ev263)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev263))
        (tracepointer ev264)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev264-ev265
    :parameters ()
    :precondition
    (and
        (tracepointer ev264)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev264))
        (tracepointer ev265)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev265-ev266
    :parameters ()
    :precondition
    (and
        (tracepointer ev265)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev265))
        (tracepointer ev266)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev266-ev267
    :parameters ()
    :precondition
    (and
        (tracepointer ev266)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev266))
        (tracepointer ev267)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev267-ev268
    :parameters ()
    :precondition
    (and
        (tracepointer ev267)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev267))
        (tracepointer ev268)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev268-ev269
    :parameters ()
    :precondition
    (and
        (tracepointer ev268)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev268))
        (tracepointer ev269)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev269-ev270
    :parameters ()
    :precondition
    (and
        (tracepointer ev269)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev269))
        (tracepointer ev270)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev270-ev271
    :parameters ()
    :precondition
    (and
        (tracepointer ev270)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev270))
        (tracepointer ev271)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev271-ev272
    :parameters ()
    :precondition
    (and
        (tracepointer ev271)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev271))
        (tracepointer ev272)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev272-ev273
    :parameters ()
    :precondition
    (and
        (tracepointer ev272)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev272))
        (tracepointer ev273)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev273-ev274
    :parameters ()
    :precondition
    (and
        (tracepointer ev273)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev273))
        (tracepointer ev274)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev274-ev275
    :parameters ()
    :precondition
    (and
        (tracepointer ev274)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev274))
        (tracepointer ev275)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev275-ev276
    :parameters ()
    :precondition
    (and
        (tracepointer ev275)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev275))
        (tracepointer ev276)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityq-ev276-ev277
    :parameters ()
    :precondition
    (and
        (tracepointer ev276)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev276))
        (tracepointer ev277)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev277-ev278
    :parameters ()
    :precondition
    (and
        (tracepointer ev277)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev277))
        (tracepointer ev278)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev278-ev279
    :parameters ()
    :precondition
    (and
        (tracepointer ev278)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev278))
        (tracepointer ev279)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev279-ev280
    :parameters ()
    :precondition
    (and
        (tracepointer ev279)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev279))
        (tracepointer ev280)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev280-ev281
    :parameters ()
    :precondition
    (and
        (tracepointer ev280)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev280))
        (tracepointer ev281)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev281-ev282
    :parameters ()
    :precondition
    (and
        (tracepointer ev281)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev281))
        (tracepointer ev282)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev282-ev283
    :parameters ()
    :precondition
    (and
        (tracepointer ev282)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev282))
        (tracepointer ev283)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev283-ev284
    :parameters ()
    :precondition
    (and
        (tracepointer ev283)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev283))
        (tracepointer ev284)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev284-ev285
    :parameters ()
    :precondition
    (and
        (tracepointer ev284)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev284))
        (tracepointer ev285)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev285-ev286
    :parameters ()
    :precondition
    (and
        (tracepointer ev285)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev285))
        (tracepointer ev286)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev286-ev287
    :parameters ()
    :precondition
    (and
        (tracepointer ev286)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev286))
        (tracepointer ev287)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev287-ev288
    :parameters ()
    :precondition
    (and
        (tracepointer ev287)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev287))
        (tracepointer ev288)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev288-ev289
    :parameters ()
    :precondition
    (and
        (tracepointer ev288)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev288))
        (tracepointer ev289)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev289-ev290
    :parameters ()
    :precondition
    (and
        (tracepointer ev289)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev289))
        (tracepointer ev290)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev290-ev291
    :parameters ()
    :precondition
    (and
        (tracepointer ev290)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev290))
        (tracepointer ev291)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev291-ev292
    :parameters ()
    :precondition
    (and
        (tracepointer ev291)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev291))
        (tracepointer ev292)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev292-ev293
    :parameters ()
    :precondition
    (and
        (tracepointer ev292)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev292))
        (tracepointer ev293)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev293-ev294
    :parameters ()
    :precondition
    (and
        (tracepointer ev293)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev293))
        (tracepointer ev294)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev294-ev295
    :parameters ()
    :precondition
    (and
        (tracepointer ev294)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev294))
        (tracepointer ev295)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev295-ev296
    :parameters ()
    :precondition
    (and
        (tracepointer ev295)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev295))
        (tracepointer ev296)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev296-ev297
    :parameters ()
    :precondition
    (and
        (tracepointer ev296)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev296))
        (tracepointer ev297)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev297-ev298
    :parameters ()
    :precondition
    (and
        (tracepointer ev297)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev297))
        (tracepointer ev298)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev298-ev299
    :parameters ()
    :precondition
    (and
        (tracepointer ev298)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev298))
        (tracepointer ev299)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev299-ev300
    :parameters ()
    :precondition
    (and
        (tracepointer ev299)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev299))
        (tracepointer ev300)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev300-ev301
    :parameters ()
    :precondition
    (and
        (tracepointer ev300)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev300))
        (tracepointer ev301)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev301-ev302
    :parameters ()
    :precondition
    (and
        (tracepointer ev301)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev301))
        (tracepointer ev302)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev302-ev303
    :parameters ()
    :precondition
    (and
        (tracepointer ev302)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev302))
        (tracepointer ev303)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev303-ev304
    :parameters ()
    :precondition
    (and
        (tracepointer ev303)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev303))
        (tracepointer ev304)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev304-ev305
    :parameters ()
    :precondition
    (and
        (tracepointer ev304)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev304))
        (tracepointer ev305)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev305-ev306
    :parameters ()
    :precondition
    (and
        (tracepointer ev305)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev305))
        (tracepointer ev306)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev306-ev307
    :parameters ()
    :precondition
    (and
        (tracepointer ev306)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev306))
        (tracepointer ev307)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev307-ev308
    :parameters ()
    :precondition
    (and
        (tracepointer ev307)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev307))
        (tracepointer ev308)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev308-ev309
    :parameters ()
    :precondition
    (and
        (tracepointer ev308)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev308))
        (tracepointer ev309)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev309-ev310
    :parameters ()
    :precondition
    (and
        (tracepointer ev309)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev309))
        (tracepointer ev310)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev310-ev311
    :parameters ()
    :precondition
    (and
        (tracepointer ev310)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev310))
        (tracepointer ev311)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev311-ev312
    :parameters ()
    :precondition
    (and
        (tracepointer ev311)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev311))
        (tracepointer ev312)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev312-ev313
    :parameters ()
    :precondition
    (and
        (tracepointer ev312)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev312))
        (tracepointer ev313)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev313-ev314
    :parameters ()
    :precondition
    (and
        (tracepointer ev313)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev313))
        (tracepointer ev314)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev314-ev315
    :parameters ()
    :precondition
    (and
        (tracepointer ev314)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev314))
        (tracepointer ev315)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev315-ev316
    :parameters ()
    :precondition
    (and
        (tracepointer ev315)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev315))
        (tracepointer ev316)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev316-ev317
    :parameters ()
    :precondition
    (and
        (tracepointer ev316)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev316))
        (tracepointer ev317)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev317-ev318
    :parameters ()
    :precondition
    (and
        (tracepointer ev317)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev317))
        (tracepointer ev318)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev318-ev319
    :parameters ()
    :precondition
    (and
        (tracepointer ev318)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev318))
        (tracepointer ev319)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev319-ev320
    :parameters ()
    :precondition
    (and
        (tracepointer ev319)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev319))
        (tracepointer ev320)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev320-ev321
    :parameters ()
    :precondition
    (and
        (tracepointer ev320)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev320))
        (tracepointer ev321)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev321-ev322
    :parameters ()
    :precondition
    (and
        (tracepointer ev321)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev321))
        (tracepointer ev322)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev322-ev323
    :parameters ()
    :precondition
    (and
        (tracepointer ev322)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev322))
        (tracepointer ev323)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev323-ev324
    :parameters ()
    :precondition
    (and
        (tracepointer ev323)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev323))
        (tracepointer ev324)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev324-ev325
    :parameters ()
    :precondition
    (and
        (tracepointer ev324)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev324))
        (tracepointer ev325)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev325-ev326
    :parameters ()
    :precondition
    (and
        (tracepointer ev325)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev325))
        (tracepointer ev326)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev326-ev327
    :parameters ()
    :precondition
    (and
        (tracepointer ev326)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev326))
        (tracepointer ev327)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev327-ev328
    :parameters ()
    :precondition
    (and
        (tracepointer ev327)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev327))
        (tracepointer ev328)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev328-ev329
    :parameters ()
    :precondition
    (and
        (tracepointer ev328)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev328))
        (tracepointer ev329)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev329-ev330
    :parameters ()
    :precondition
    (and
        (tracepointer ev329)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev329))
        (tracepointer ev330)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev330-ev331
    :parameters ()
    :precondition
    (and
        (tracepointer ev330)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev330))
        (tracepointer ev331)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev331-ev332
    :parameters ()
    :precondition
    (and
        (tracepointer ev331)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev331))
        (tracepointer ev332)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev332-ev333
    :parameters ()
    :precondition
    (and
        (tracepointer ev332)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev332))
        (tracepointer ev333)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev333-ev334
    :parameters ()
    :precondition
    (and
        (tracepointer ev333)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev333))
        (tracepointer ev334)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev334-ev335
    :parameters ()
    :precondition
    (and
        (tracepointer ev334)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev334))
        (tracepointer ev335)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev335-ev336
    :parameters ()
    :precondition
    (and
        (tracepointer ev335)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev335))
        (tracepointer ev336)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev336-ev337
    :parameters ()
    :precondition
    (and
        (tracepointer ev336)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev336))
        (tracepointer ev337)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev337-ev338
    :parameters ()
    :precondition
    (and
        (tracepointer ev337)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev337))
        (tracepointer ev338)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev338-ev339
    :parameters ()
    :precondition
    (and
        (tracepointer ev338)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev338))
        (tracepointer ev339)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev339-ev340
    :parameters ()
    :precondition
    (and
        (tracepointer ev339)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev339))
        (tracepointer ev340)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev340-ev341
    :parameters ()
    :precondition
    (and
        (tracepointer ev340)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev340))
        (tracepointer ev341)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev341-ev342
    :parameters ()
    :precondition
    (and
        (tracepointer ev341)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev341))
        (tracepointer ev342)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev342-ev343
    :parameters ()
    :precondition
    (and
        (tracepointer ev342)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev342))
        (tracepointer ev343)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev343-ev344
    :parameters ()
    :precondition
    (and
        (tracepointer ev343)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev343))
        (tracepointer ev344)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev344-ev345
    :parameters ()
    :precondition
    (and
        (tracepointer ev344)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev344))
        (tracepointer ev345)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev345-ev346
    :parameters ()
    :precondition
    (and
        (tracepointer ev345)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev345))
        (tracepointer ev346)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev346-ev347
    :parameters ()
    :precondition
    (and
        (tracepointer ev346)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev346))
        (tracepointer ev347)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev347-ev348
    :parameters ()
    :precondition
    (and
        (tracepointer ev347)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev347))
        (tracepointer ev348)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev348-ev349
    :parameters ()
    :precondition
    (and
        (tracepointer ev348)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev348))
        (tracepointer ev349)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev349-ev350
    :parameters ()
    :precondition
    (and
        (tracepointer ev349)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev349))
        (tracepointer ev350)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev350-ev351
    :parameters ()
    :precondition
    (and
        (tracepointer ev350)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev350))
        (tracepointer ev351)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev351-ev352
    :parameters ()
    :precondition
    (and
        (tracepointer ev351)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev351))
        (tracepointer ev352)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev352-ev353
    :parameters ()
    :precondition
    (and
        (tracepointer ev352)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev352))
        (tracepointer ev353)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev353-ev354
    :parameters ()
    :precondition
    (and
        (tracepointer ev353)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev353))
        (tracepointer ev354)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev354-ev355
    :parameters ()
    :precondition
    (and
        (tracepointer ev354)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev354))
        (tracepointer ev355)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev355-ev356
    :parameters ()
    :precondition
    (and
        (tracepointer ev355)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev355))
        (tracepointer ev356)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev356-ev357
    :parameters ()
    :precondition
    (and
        (tracepointer ev356)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev356))
        (tracepointer ev357)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev357-ev358
    :parameters ()
    :precondition
    (and
        (tracepointer ev357)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev357))
        (tracepointer ev358)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev358-ev359
    :parameters ()
    :precondition
    (and
        (tracepointer ev358)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev358))
        (tracepointer ev359)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev359-ev360
    :parameters ()
    :precondition
    (and
        (tracepointer ev359)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev359))
        (tracepointer ev360)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev360-ev361
    :parameters ()
    :precondition
    (and
        (tracepointer ev360)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev360))
        (tracepointer ev361)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityq-ev361-ev362
    :parameters ()
    :precondition
    (and
        (tracepointer ev361)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev361))
        (tracepointer ev362)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev362-ev363
    :parameters ()
    :precondition
    (and
        (tracepointer ev362)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev362))
        (tracepointer ev363)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev363-ev364
    :parameters ()
    :precondition
    (and
        (tracepointer ev363)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev363))
        (tracepointer ev364)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev364-ev365
    :parameters ()
    :precondition
    (and
        (tracepointer ev364)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev364))
        (tracepointer ev365)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev365-ev366
    :parameters ()
    :precondition
    (and
        (tracepointer ev365)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev365))
        (tracepointer ev366)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev366-ev367
    :parameters ()
    :precondition
    (and
        (tracepointer ev366)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev366))
        (tracepointer ev367)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev367-ev368
    :parameters ()
    :precondition
    (and
        (tracepointer ev367)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev367))
        (tracepointer ev368)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev368-ev369
    :parameters ()
    :precondition
    (and
        (tracepointer ev368)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev368))
        (tracepointer ev369)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev369-ev370
    :parameters ()
    :precondition
    (and
        (tracepointer ev369)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev369))
        (tracepointer ev370)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev370-ev371
    :parameters ()
    :precondition
    (and
        (tracepointer ev370)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev370))
        (tracepointer ev371)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev371-ev372
    :parameters ()
    :precondition
    (and
        (tracepointer ev371)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev371))
        (tracepointer ev372)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev372-ev373
    :parameters ()
    :precondition
    (and
        (tracepointer ev372)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev372))
        (tracepointer ev373)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev373-ev374
    :parameters ()
    :precondition
    (and
        (tracepointer ev373)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev373))
        (tracepointer ev374)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev374-ev375
    :parameters ()
    :precondition
    (and
        (tracepointer ev374)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev374))
        (tracepointer ev375)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev375-ev376
    :parameters ()
    :precondition
    (and
        (tracepointer ev375)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev375))
        (tracepointer ev376)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev376-ev377
    :parameters ()
    :precondition
    (and
        (tracepointer ev376)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev376))
        (tracepointer ev377)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev377-ev378
    :parameters ()
    :precondition
    (and
        (tracepointer ev377)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev377))
        (tracepointer ev378)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev378-ev379
    :parameters ()
    :precondition
    (and
        (tracepointer ev378)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev378))
        (tracepointer ev379)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev379-ev380
    :parameters ()
    :precondition
    (and
        (tracepointer ev379)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev379))
        (tracepointer ev380)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev380-ev381
    :parameters ()
    :precondition
    (and
        (tracepointer ev380)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev380))
        (tracepointer ev381)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev381-ev382
    :parameters ()
    :precondition
    (and
        (tracepointer ev381)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev381))
        (tracepointer ev382)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev382-ev383
    :parameters ()
    :precondition
    (and
        (tracepointer ev382)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev382))
        (tracepointer ev383)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev383-ev384
    :parameters ()
    :precondition
    (and
        (tracepointer ev383)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev383))
        (tracepointer ev384)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev384-ev385
    :parameters ()
    :precondition
    (and
        (tracepointer ev384)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev384))
        (tracepointer ev385)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev385-ev386
    :parameters ()
    :precondition
    (and
        (tracepointer ev385)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev385))
        (tracepointer ev386)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev386-ev387
    :parameters ()
    :precondition
    (and
        (tracepointer ev386)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev386))
        (tracepointer ev387)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev387-ev388
    :parameters ()
    :precondition
    (and
        (tracepointer ev387)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev387))
        (tracepointer ev388)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev388-ev389
    :parameters ()
    :precondition
    (and
        (tracepointer ev388)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev388))
        (tracepointer ev389)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev389-ev390
    :parameters ()
    :precondition
    (and
        (tracepointer ev389)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev389))
        (tracepointer ev390)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev390-ev391
    :parameters ()
    :precondition
    (and
        (tracepointer ev390)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev390))
        (tracepointer ev391)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev391-ev392
    :parameters ()
    :precondition
    (and
        (tracepointer ev391)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev391))
        (tracepointer ev392)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev392-ev393
    :parameters ()
    :precondition
    (and
        (tracepointer ev392)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev392))
        (tracepointer ev393)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev393-ev394
    :parameters ()
    :precondition
    (and
        (tracepointer ev393)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev393))
        (tracepointer ev394)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev394-ev395
    :parameters ()
    :precondition
    (and
        (tracepointer ev394)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev394))
        (tracepointer ev395)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev395-ev396
    :parameters ()
    :precondition
    (and
        (tracepointer ev395)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev395))
        (tracepointer ev396)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev396-ev397
    :parameters ()
    :precondition
    (and
        (tracepointer ev396)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev396))
        (tracepointer ev397)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev397-ev398
    :parameters ()
    :precondition
    (and
        (tracepointer ev397)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev397))
        (tracepointer ev398)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev398-ev399
    :parameters ()
    :precondition
    (and
        (tracepointer ev398)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev398))
        (tracepointer ev399)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev399-ev400
    :parameters ()
    :precondition
    (and
        (tracepointer ev399)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev399))
        (tracepointer ev400)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev400-ev401
    :parameters ()
    :precondition
    (and
        (tracepointer ev400)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev400))
        (tracepointer ev401)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev401-ev402
    :parameters ()
    :precondition
    (and
        (tracepointer ev401)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev401))
        (tracepointer ev402)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev402-ev403
    :parameters ()
    :precondition
    (and
        (tracepointer ev402)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev402))
        (tracepointer ev403)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev403-ev404
    :parameters ()
    :precondition
    (and
        (tracepointer ev403)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev403))
        (tracepointer ev404)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev404-ev405
    :parameters ()
    :precondition
    (and
        (tracepointer ev404)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev404))
        (tracepointer ev405)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev405-ev406
    :parameters ()
    :precondition
    (and
        (tracepointer ev405)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev405))
        (tracepointer ev406)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev406-ev407
    :parameters ()
    :precondition
    (and
        (tracepointer ev406)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev406))
        (tracepointer ev407)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev407-ev408
    :parameters ()
    :precondition
    (and
        (tracepointer ev407)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev407))
        (tracepointer ev408)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev408-ev409
    :parameters ()
    :precondition
    (and
        (tracepointer ev408)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev408))
        (tracepointer ev409)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev409-ev410
    :parameters ()
    :precondition
    (and
        (tracepointer ev409)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev409))
        (tracepointer ev410)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev410-ev411
    :parameters ()
    :precondition
    (and
        (tracepointer ev410)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev410))
        (tracepointer ev411)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev411-ev412
    :parameters ()
    :precondition
    (and
        (tracepointer ev411)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev411))
        (tracepointer ev412)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev412-ev413
    :parameters ()
    :precondition
    (and
        (tracepointer ev412)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev412))
        (tracepointer ev413)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev413-ev414
    :parameters ()
    :precondition
    (and
        (tracepointer ev413)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev413))
        (tracepointer ev414)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev414-ev415
    :parameters ()
    :precondition
    (and
        (tracepointer ev414)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev414))
        (tracepointer ev415)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev415-ev416
    :parameters ()
    :precondition
    (and
        (tracepointer ev415)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev415))
        (tracepointer ev416)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev416-ev417
    :parameters ()
    :precondition
    (and
        (tracepointer ev416)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev416))
        (tracepointer ev417)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev417-ev418
    :parameters ()
    :precondition
    (and
        (tracepointer ev417)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev417))
        (tracepointer ev418)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev418-ev419
    :parameters ()
    :precondition
    (and
        (tracepointer ev418)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev418))
        (tracepointer ev419)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev419-ev420
    :parameters ()
    :precondition
    (and
        (tracepointer ev419)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev419))
        (tracepointer ev420)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev420-ev421
    :parameters ()
    :precondition
    (and
        (tracepointer ev420)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev420))
        (tracepointer ev421)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev421-ev422
    :parameters ()
    :precondition
    (and
        (tracepointer ev421)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev421))
        (tracepointer ev422)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev422-ev423
    :parameters ()
    :precondition
    (and
        (tracepointer ev422)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev422))
        (tracepointer ev423)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev423-ev424
    :parameters ()
    :precondition
    (and
        (tracepointer ev423)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev423))
        (tracepointer ev424)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev424-ev425
    :parameters ()
    :precondition
    (and
        (tracepointer ev424)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev424))
        (tracepointer ev425)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev425-ev426
    :parameters ()
    :precondition
    (and
        (tracepointer ev425)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev425))
        (tracepointer ev426)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev426-ev427
    :parameters ()
    :precondition
    (and
        (tracepointer ev426)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev426))
        (tracepointer ev427)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev427-ev428
    :parameters ()
    :precondition
    (and
        (tracepointer ev427)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev427))
        (tracepointer ev428)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev428-ev429
    :parameters ()
    :precondition
    (and
        (tracepointer ev428)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev428))
        (tracepointer ev429)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev429-ev430
    :parameters ()
    :precondition
    (and
        (tracepointer ev429)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev429))
        (tracepointer ev430)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev430-ev431
    :parameters ()
    :precondition
    (and
        (tracepointer ev430)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev430))
        (tracepointer ev431)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev431-ev432
    :parameters ()
    :precondition
    (and
        (tracepointer ev431)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev431))
        (tracepointer ev432)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev432-ev433
    :parameters ()
    :precondition
    (and
        (tracepointer ev432)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev432))
        (tracepointer ev433)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev433-ev434
    :parameters ()
    :precondition
    (and
        (tracepointer ev433)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev433))
        (tracepointer ev434)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev434-ev435
    :parameters ()
    :precondition
    (and
        (tracepointer ev434)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev434))
        (tracepointer ev435)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev435-ev436
    :parameters ()
    :precondition
    (and
        (tracepointer ev435)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev435))
        (tracepointer ev436)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev436-ev437
    :parameters ()
    :precondition
    (and
        (tracepointer ev436)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev436))
        (tracepointer ev437)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev437-ev438
    :parameters ()
    :precondition
    (and
        (tracepointer ev437)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev437))
        (tracepointer ev438)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev438-ev439
    :parameters ()
    :precondition
    (and
        (tracepointer ev438)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev438))
        (tracepointer ev439)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev439-ev440
    :parameters ()
    :precondition
    (and
        (tracepointer ev439)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev439))
        (tracepointer ev440)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityr-ev440-ev441
    :parameters ()
    :precondition
    (and
        (tracepointer ev440)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev440))
        (tracepointer ev441)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev441-ev442
    :parameters ()
    :precondition
    (and
        (tracepointer ev441)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev441))
        (tracepointer ev442)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev442-ev443
    :parameters ()
    :precondition
    (and
        (tracepointer ev442)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev442))
        (tracepointer ev443)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev443-ev444
    :parameters ()
    :precondition
    (and
        (tracepointer ev443)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev443))
        (tracepointer ev444)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev444-ev445
    :parameters ()
    :precondition
    (and
        (tracepointer ev444)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev444))
        (tracepointer ev445)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev445-ev446
    :parameters ()
    :precondition
    (and
        (tracepointer ev445)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev445))
        (tracepointer ev446)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev446-ev447
    :parameters ()
    :precondition
    (and
        (tracepointer ev446)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev446))
        (tracepointer ev447)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev447-ev448
    :parameters ()
    :precondition
    (and
        (tracepointer ev447)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev447))
        (tracepointer ev448)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev448-ev449
    :parameters ()
    :precondition
    (and
        (tracepointer ev448)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev448))
        (tracepointer ev449)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev449-ev450
    :parameters ()
    :precondition
    (and
        (tracepointer ev449)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev449))
        (tracepointer ev450)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev450-ev451
    :parameters ()
    :precondition
    (and
        (tracepointer ev450)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev450))
        (tracepointer ev451)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev451-ev452
    :parameters ()
    :precondition
    (and
        (tracepointer ev451)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev451))
        (tracepointer ev452)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev452-ev453
    :parameters ()
    :precondition
    (and
        (tracepointer ev452)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev452))
        (tracepointer ev453)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev453-ev454
    :parameters ()
    :precondition
    (and
        (tracepointer ev453)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev453))
        (tracepointer ev454)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev454-ev455
    :parameters ()
    :precondition
    (and
        (tracepointer ev454)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev454))
        (tracepointer ev455)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev455-ev456
    :parameters ()
    :precondition
    (and
        (tracepointer ev455)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev455))
        (tracepointer ev456)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev456-ev457
    :parameters ()
    :precondition
    (and
        (tracepointer ev456)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev456))
        (tracepointer ev457)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev457-ev458
    :parameters ()
    :precondition
    (and
        (tracepointer ev457)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev457))
        (tracepointer ev458)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev458-ev459
    :parameters ()
    :precondition
    (and
        (tracepointer ev458)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev458))
        (tracepointer ev459)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev459-ev460
    :parameters ()
    :precondition
    (and
        (tracepointer ev459)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev459))
        (tracepointer ev460)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev460-ev461
    :parameters ()
    :precondition
    (and
        (tracepointer ev460)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev460))
        (tracepointer ev461)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev461-ev462
    :parameters ()
    :precondition
    (and
        (tracepointer ev461)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev461))
        (tracepointer ev462)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev462-ev463
    :parameters ()
    :precondition
    (and
        (tracepointer ev462)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev462))
        (tracepointer ev463)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev463-ev464
    :parameters ()
    :precondition
    (and
        (tracepointer ev463)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev463))
        (tracepointer ev464)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev464-ev465
    :parameters ()
    :precondition
    (and
        (tracepointer ev464)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev464))
        (tracepointer ev465)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev465-ev466
    :parameters ()
    :precondition
    (and
        (tracepointer ev465)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev465))
        (tracepointer ev466)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev466-ev467
    :parameters ()
    :precondition
    (and
        (tracepointer ev466)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev466))
        (tracepointer ev467)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev467-ev468
    :parameters ()
    :precondition
    (and
        (tracepointer ev467)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev467))
        (tracepointer ev468)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev468-ev469
    :parameters ()
    :precondition
    (and
        (tracepointer ev468)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev468))
        (tracepointer ev469)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityr-ev469-ev470
    :parameters ()
    :precondition
    (and
        (tracepointer ev469)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev469))
        (tracepointer ev470)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev470-ev471
    :parameters ()
    :precondition
    (and
        (tracepointer ev470)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev470))
        (tracepointer ev471)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev471-ev472
    :parameters ()
    :precondition
    (and
        (tracepointer ev471)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev471))
        (tracepointer ev472)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev472-ev473
    :parameters ()
    :precondition
    (and
        (tracepointer ev472)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev472))
        (tracepointer ev473)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev473-ev474
    :parameters ()
    :precondition
    (and
        (tracepointer ev473)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev473))
        (tracepointer ev474)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev474-ev475
    :parameters ()
    :precondition
    (and
        (tracepointer ev474)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev474))
        (tracepointer ev475)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev475-ev476
    :parameters ()
    :precondition
    (and
        (tracepointer ev475)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev475))
        (tracepointer ev476)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev476-ev477
    :parameters ()
    :precondition
    (and
        (tracepointer ev476)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev476))
        (tracepointer ev477)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev477-ev478
    :parameters ()
    :precondition
    (and
        (tracepointer ev477)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev477))
        (tracepointer ev478)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev478-ev479
    :parameters ()
    :precondition
    (and
        (tracepointer ev478)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev478))
        (tracepointer ev479)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev479-ev480
    :parameters ()
    :precondition
    (and
        (tracepointer ev479)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev479))
        (tracepointer ev480)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev480-ev481
    :parameters ()
    :precondition
    (and
        (tracepointer ev480)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev480))
        (tracepointer ev481)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev481-ev482
    :parameters ()
    :precondition
    (and
        (tracepointer ev481)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev481))
        (tracepointer ev482)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev482-ev483
    :parameters ()
    :precondition
    (and
        (tracepointer ev482)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev482))
        (tracepointer ev483)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev483-ev484
    :parameters ()
    :precondition
    (and
        (tracepointer ev483)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev483))
        (tracepointer ev484)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev484-ev485
    :parameters ()
    :precondition
    (and
        (tracepointer ev484)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev484))
        (tracepointer ev485)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev485-ev486
    :parameters ()
    :precondition
    (and
        (tracepointer ev485)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev485))
        (tracepointer ev486)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev486-ev487
    :parameters ()
    :precondition
    (and
        (tracepointer ev486)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev486))
        (tracepointer ev487)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev487-ev488
    :parameters ()
    :precondition
    (and
        (tracepointer ev487)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev487))
        (tracepointer ev488)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev488-ev489
    :parameters ()
    :precondition
    (and
        (tracepointer ev488)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev488))
        (tracepointer ev489)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev489-ev490
    :parameters ()
    :precondition
    (and
        (tracepointer ev489)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev489))
        (tracepointer ev490)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev490-ev491
    :parameters ()
    :precondition
    (and
        (tracepointer ev490)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev490))
        (tracepointer ev491)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev491-ev492
    :parameters ()
    :precondition
    (and
        (tracepointer ev491)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev491))
        (tracepointer ev492)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev492-ev493
    :parameters ()
    :precondition
    (and
        (tracepointer ev492)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev492))
        (tracepointer ev493)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev493-ev494
    :parameters ()
    :precondition
    (and
        (tracepointer ev493)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev493))
        (tracepointer ev494)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev494-ev495
    :parameters ()
    :precondition
    (and
        (tracepointer ev494)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev494))
        (tracepointer ev495)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev495-ev496
    :parameters ()
    :precondition
    (and
        (tracepointer ev495)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev495))
        (tracepointer ev496)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev496-ev497
    :parameters ()
    :precondition
    (and
        (tracepointer ev496)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev496))
        (tracepointer ev497)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev497-ev498
    :parameters ()
    :precondition
    (and
        (tracepointer ev497)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev497))
        (tracepointer ev498)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev498-ev499
    :parameters ()
    :precondition
    (and
        (tracepointer ev498)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev498))
        (tracepointer ev499)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev499-ev500
    :parameters ()
    :precondition
    (and
        (tracepointer ev499)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev499))
        (tracepointer ev500)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev500-ev501
    :parameters ()
    :precondition
    (and
        (tracepointer ev500)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev500))
        (tracepointer ev501)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev501-ev502
    :parameters ()
    :precondition
    (and
        (tracepointer ev501)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev501))
        (tracepointer ev502)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev502-ev503
    :parameters ()
    :precondition
    (and
        (tracepointer ev502)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev502))
        (tracepointer ev503)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev503-ev504
    :parameters ()
    :precondition
    (and
        (tracepointer ev503)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev503))
        (tracepointer ev504)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev504-ev505
    :parameters ()
    :precondition
    (and
        (tracepointer ev504)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev504))
        (tracepointer ev505)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev505-ev506
    :parameters ()
    :precondition
    (and
        (tracepointer ev505)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev505))
        (tracepointer ev506)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev506-ev507
    :parameters ()
    :precondition
    (and
        (tracepointer ev506)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev506))
        (tracepointer ev507)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev507-ev508
    :parameters ()
    :precondition
    (and
        (tracepointer ev507)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev507))
        (tracepointer ev508)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev508-ev509
    :parameters ()
    :precondition
    (and
        (tracepointer ev508)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev508))
        (tracepointer ev509)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev509-ev510
    :parameters ()
    :precondition
    (and
        (tracepointer ev509)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev509))
        (tracepointer ev510)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev510-ev511
    :parameters ()
    :precondition
    (and
        (tracepointer ev510)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev510))
        (tracepointer ev511)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev511-ev512
    :parameters ()
    :precondition
    (and
        (tracepointer ev511)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev511))
        (tracepointer ev512)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev512-ev513
    :parameters ()
    :precondition
    (and
        (tracepointer ev512)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev512))
        (tracepointer ev513)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev513-ev514
    :parameters ()
    :precondition
    (and
        (tracepointer ev513)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev513))
        (tracepointer ev514)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev514-ev515
    :parameters ()
    :precondition
    (and
        (tracepointer ev514)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev514))
        (tracepointer ev515)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev515-ev516
    :parameters ()
    :precondition
    (and
        (tracepointer ev515)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev515))
        (tracepointer ev516)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev516-ev517
    :parameters ()
    :precondition
    (and
        (tracepointer ev516)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev516))
        (tracepointer ev517)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev517-ev518
    :parameters ()
    :precondition
    (and
        (tracepointer ev517)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev517))
        (tracepointer ev518)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev518-ev519
    :parameters ()
    :precondition
    (and
        (tracepointer ev518)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev518))
        (tracepointer ev519)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev519-ev520
    :parameters ()
    :precondition
    (and
        (tracepointer ev519)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev519))
        (tracepointer ev520)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev520-ev521
    :parameters ()
    :precondition
    (and
        (tracepointer ev520)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev520))
        (tracepointer ev521)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev521-ev522
    :parameters ()
    :precondition
    (and
        (tracepointer ev521)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev521))
        (tracepointer ev522)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev522-ev523
    :parameters ()
    :precondition
    (and
        (tracepointer ev522)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev522))
        (tracepointer ev523)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityh-ev523-ev524
    :parameters ()
    :precondition
    (and
        (tracepointer ev523)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev523))
        (tracepointer ev524)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev524-ev525
    :parameters ()
    :precondition
    (and
        (tracepointer ev524)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev524))
        (tracepointer ev525)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev525-ev526
    :parameters ()
    :precondition
    (and
        (tracepointer ev525)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev525))
        (tracepointer ev526)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev526-ev527
    :parameters ()
    :precondition
    (and
        (tracepointer ev526)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev526))
        (tracepointer ev527)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev527-ev528
    :parameters ()
    :precondition
    (and
        (tracepointer ev527)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev527))
        (tracepointer ev528)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev528-ev529
    :parameters ()
    :precondition
    (and
        (tracepointer ev528)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev528))
        (tracepointer ev529)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev529-ev530
    :parameters ()
    :precondition
    (and
        (tracepointer ev529)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev529))
        (tracepointer ev530)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev530-ev531
    :parameters ()
    :precondition
    (and
        (tracepointer ev530)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev530))
        (tracepointer ev531)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev531-ev532
    :parameters ()
    :precondition
    (and
        (tracepointer ev531)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev531))
        (tracepointer ev532)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityu-ev532-ev533
    :parameters ()
    :precondition
    (and
        (tracepointer ev532)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev532))
        (tracepointer ev533)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev533-ev534
    :parameters ()
    :precondition
    (and
        (tracepointer ev533)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev533))
        (tracepointer ev534)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev534-ev535
    :parameters ()
    :precondition
    (and
        (tracepointer ev534)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev534))
        (tracepointer ev535)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev535-ev536
    :parameters ()
    :precondition
    (and
        (tracepointer ev535)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev535))
        (tracepointer ev536)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev536-ev537
    :parameters ()
    :precondition
    (and
        (tracepointer ev536)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev536))
        (tracepointer ev537)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev537-ev538
    :parameters ()
    :precondition
    (and
        (tracepointer ev537)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev537))
        (tracepointer ev538)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev538-ev539
    :parameters ()
    :precondition
    (and
        (tracepointer ev538)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev538))
        (tracepointer ev539)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev539-ev540
    :parameters ()
    :precondition
    (and
        (tracepointer ev539)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev539))
        (tracepointer ev540)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev540-ev541
    :parameters ()
    :precondition
    (and
        (tracepointer ev540)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev540))
        (tracepointer ev541)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev541-ev542
    :parameters ()
    :precondition
    (and
        (tracepointer ev541)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev541))
        (tracepointer ev542)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev542-ev543
    :parameters ()
    :precondition
    (and
        (tracepointer ev542)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev542))
        (tracepointer ev543)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev543-ev544
    :parameters ()
    :precondition
    (and
        (tracepointer ev543)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev543))
        (tracepointer ev544)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev544-ev545
    :parameters ()
    :precondition
    (and
        (tracepointer ev544)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev544))
        (tracepointer ev545)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev545-ev546
    :parameters ()
    :precondition
    (and
        (tracepointer ev545)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev545))
        (tracepointer ev546)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev546-ev547
    :parameters ()
    :precondition
    (and
        (tracepointer ev546)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev546))
        (tracepointer ev547)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityo-ev547-ev548
    :parameters ()
    :precondition
    (and
        (tracepointer ev547)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev547))
        (tracepointer ev548)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityg-ev548-ev549
    :parameters ()
    :precondition
    (and
        (tracepointer ev548)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev548))
        (tracepointer ev549)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityn-ev549-ev550
    :parameters ()
    :precondition
    (and
        (tracepointer ev549)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev549))
        (tracepointer ev550)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev550-ev551
    :parameters ()
    :precondition
    (and
        (tracepointer ev550)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev550))
        (tracepointer ev551)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityf-ev551-ev552
    :parameters ()
    :precondition
    (and
        (tracepointer ev551)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev551))
        (tracepointer ev552)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev552-ev553
    :parameters ()
    :precondition
    (and
        (tracepointer ev552)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev552))
        (tracepointer ev553)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev553-ev554
    :parameters ()
    :precondition
    (and
        (tracepointer ev553)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev553))
        (tracepointer ev554)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityk-ev554-ev555
    :parameters ()
    :precondition
    (and
        (tracepointer ev554)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev554))
        (tracepointer ev555)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityp-ev555-ev556
    :parameters ()
    :precondition
    (and
        (tracepointer ev555)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev555))
        (tracepointer ev556)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitys-ev556-ev557
    :parameters ()
    :precondition
    (and
        (tracepointer ev556)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev556))
        (tracepointer ev557)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityb-ev557-ev558
    :parameters ()
    :precondition
    (and
        (tracepointer ev557)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev557))
        (tracepointer ev558)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityi-ev558-ev559
    :parameters ()
    :precondition
    (and
        (tracepointer ev558)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev558))
        (tracepointer ev559)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev559-ev560
    :parameters ()
    :precondition
    (and
        (tracepointer ev559)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev559))
        (tracepointer ev560)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev560-ev561
    :parameters ()
    :precondition
    (and
        (tracepointer ev560)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev560))
        (tracepointer ev561)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityc-ev561-ev562
    :parameters ()
    :precondition
    (and
        (tracepointer ev561)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev561))
        (tracepointer ev562)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitye-ev562-ev563
    :parameters ()
    :precondition
    (and
        (tracepointer ev562)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev562))
        (tracepointer ev563)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev563-ev564
    :parameters ()
    :precondition
    (and
        (tracepointer ev563)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev563))
        (tracepointer ev564)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev564-ev565
    :parameters ()
    :precondition
    (and
        (tracepointer ev564)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev564))
        (tracepointer ev565)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityl-ev565-ev566
    :parameters ()
    :precondition
    (and
        (tracepointer ev565)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev565))
        (tracepointer ev566)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitya-ev566-ev567
    :parameters ()
    :precondition
    (and
        (tracepointer ev566)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev566))
        (tracepointer ev567)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityd-ev567-ev568
    :parameters ()
    :precondition
    (and
        (tracepointer ev567)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev567))
        (tracepointer ev568)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityt-ev568-ev569
    :parameters ()
    :precondition
    (and
        (tracepointer ev568)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev568))
        (tracepointer ev569)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activityj-ev569-ev570
    :parameters ()
    :precondition
    (and
        (tracepointer ev569)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev569))
        (tracepointer ev570)
        (increase (total-cost) 1)
    )
)

(:action moveinthelog-activitym-ev570-evend
    :parameters ()
    :precondition
    (and
        (tracepointer ev570)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev570))
        (tracepointer evend)
        (increase (total-cost) 1)
    )
)

)
