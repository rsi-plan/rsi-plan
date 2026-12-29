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
(:action movesync-activityo-ev27
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev27)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev27))
        (tracepointer ev28)
    )
)

(:action movesync-activityo-ev33
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev33)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev33))
        (tracepointer ev34)
    )
)

(:action movesync-activityo-ev52
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev52)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev52))
        (tracepointer ev53)
    )
)

(:action movesync-activityo-ev66
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev66)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev66))
        (tracepointer ev67)
    )
)

(:action movesync-activityo-ev80
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev80)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev80))
        (tracepointer ev81)
    )
)

(:action movesync-activityo-ev97
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev97)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev97))
        (tracepointer ev98)
    )
)

(:action movesync-activityo-ev120
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev120)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev120))
        (tracepointer ev121)
    )
)

(:action movesync-activityo-ev148
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev148)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev148))
        (tracepointer ev149)
    )
)

(:action movesync-activityo-ev175
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev175)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev175))
        (tracepointer ev176)
    )
)

(:action movesync-activityo-ev205
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev205)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev205))
        (tracepointer ev206)
    )
)

(:action movesync-activityo-ev239
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev239)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev239))
        (tracepointer ev240)
    )
)

(:action movesync-activityo-ev263
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev263)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev263))
        (tracepointer ev264)
    )
)

(:action movesync-activityo-ev317
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev317)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev317))
        (tracepointer ev318)
    )
)

(:action movesync-activityo-ev327
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev327)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev327))
        (tracepointer ev328)
    )
)

(:action movesync-activityo-ev349
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev349)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev349))
        (tracepointer ev350)
    )
)

(:action movesync-activityo-ev404
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev404)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev404))
        (tracepointer ev405)
    )
)

(:action movesync-activityo-ev414
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev414)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev414))
        (tracepointer ev415)
    )
)

(:action movesync-activityo-ev417
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev417)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev417))
        (tracepointer ev418)
    )
)

(:action movesync-activityo-ev465
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev465)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev465))
        (tracepointer ev466)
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

(:action movesync-activityu-ev17
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev17)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev17))
        (tracepointer ev18)
    )
)

(:action movesync-activityu-ev46
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev46)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev46))
        (tracepointer ev47)
    )
)

(:action movesync-activityu-ev55
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev55)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev55))
        (tracepointer ev56)
    )
)

(:action movesync-activityu-ev93
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev93)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev93))
        (tracepointer ev94)
    )
)

(:action movesync-activityu-ev99
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev99)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev99))
        (tracepointer ev100)
    )
)

(:action movesync-activityu-ev122
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev122)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev122))
        (tracepointer ev123)
    )
)

(:action movesync-activityu-ev223
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev223)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev223))
        (tracepointer ev224)
    )
)

(:action movesync-activityu-ev249
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev249)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev249))
        (tracepointer ev250)
    )
)

(:action movesync-activityu-ev264
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev264)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev264))
        (tracepointer ev265)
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

(:action movesync-activityu-ev274
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev274)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev274))
        (tracepointer ev275)
    )
)

(:action movesync-activityu-ev287
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev287)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev287))
        (tracepointer ev288)
    )
)

(:action movesync-activityu-ev291
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev291)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev291))
        (tracepointer ev292)
    )
)

(:action movesync-activityu-ev322
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev322)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev322))
        (tracepointer ev323)
    )
)

(:action movesync-activityu-ev385
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev385)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev385))
        (tracepointer ev386)
    )
)

(:action movesync-activityu-ev398
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev398)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev398))
        (tracepointer ev399)
    )
)

(:action movesync-activityu-ev415
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev415)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev415))
        (tracepointer ev416)
    )
)

(:action movesync-activityu-ev419
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev419)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev419))
        (tracepointer ev420)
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

(:action movesync-activityb-ev8
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev8)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev8))
        (tracepointer ev9)
    )
)

(:action movesync-activityb-ev36
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev36)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev36))
        (tracepointer ev37)
    )
)

(:action movesync-activityb-ev64
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev64)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev64))
        (tracepointer ev65)
    )
)

(:action movesync-activityb-ev79
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev79)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev79))
        (tracepointer ev80)
    )
)

(:action movesync-activityb-ev87
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev87)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev87))
        (tracepointer ev88)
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

(:action movesync-activityb-ev119
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev119)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev119))
        (tracepointer ev120)
    )
)

(:action movesync-activityb-ev149
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev149)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev149))
        (tracepointer ev150)
    )
)

(:action movesync-activityb-ev170
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev170)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev170))
        (tracepointer ev171)
    )
)

(:action movesync-activityb-ev176
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev176)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev176))
        (tracepointer ev177)
    )
)

(:action movesync-activityb-ev202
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
        (token t924)
        (not (tracepointer ev202))
        (tracepointer ev203)
    )
)

(:action movesync-activityb-ev206
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev206)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev206))
        (tracepointer ev207)
    )
)

(:action movesync-activityb-ev246
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev246)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev246))
        (tracepointer ev247)
    )
)

(:action movesync-activityb-ev269
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev269)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev269))
        (tracepointer ev270)
    )
)

(:action movesync-activityb-ev282
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev282)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev282))
        (tracepointer ev283)
    )
)

(:action movesync-activityb-ev310
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev310)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev310))
        (tracepointer ev311)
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

(:action movesync-activityb-ev337
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev337)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev337))
        (tracepointer ev338)
    )
)

(:action movesync-activityb-ev338
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev338)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev338))
        (tracepointer ev339)
    )
)

(:action movesync-activityb-ev364
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev364)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev364))
        (tracepointer ev365)
    )
)

(:action movesync-activityb-ev374
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev374)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev374))
        (tracepointer ev375)
    )
)

(:action movesync-activityb-ev395
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev395)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev395))
        (tracepointer ev396)
    )
)

(:action movesync-activityb-ev406
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev406)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev406))
        (tracepointer ev407)
    )
)

(:action movesync-activityb-ev435
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev435)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev435))
        (tracepointer ev436)
    )
)

(:action movesync-activityb-ev455
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev455)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev455))
        (tracepointer ev456)
    )
)

(:action movesync-activityb-ev460
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev460)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev460))
        (tracepointer ev461)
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

(:action movesync-activitys-ev113
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev113)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev113))
        (tracepointer ev114)
    )
)

(:action movesync-activitys-ev115
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev115)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev115))
        (tracepointer ev116)
    )
)

(:action movesync-activitys-ev304
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev304)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev304))
        (tracepointer ev305)
    )
)

(:action movesync-activitys-ev450
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev450)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev450))
        (tracepointer ev451)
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

(:action movesync-activityt-ev11
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev11)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev11))
        (tracepointer ev12)
    )
)

(:action movesync-activityt-ev24
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev24)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev24))
        (tracepointer ev25)
    )
)

(:action movesync-activityt-ev44
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev44)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev44))
        (tracepointer ev45)
    )
)

(:action movesync-activityt-ev53
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev53)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev53))
        (tracepointer ev54)
    )
)

(:action movesync-activityt-ev76
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev76)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev76))
        (tracepointer ev77)
    )
)

(:action movesync-activityt-ev100
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev100)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev100))
        (tracepointer ev101)
    )
)

(:action movesync-activityt-ev156
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev156)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev156))
        (tracepointer ev157)
    )
)

(:action movesync-activityt-ev177
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev177)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev177))
        (tracepointer ev178)
    )
)

(:action movesync-activityt-ev196
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev196)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev196))
        (tracepointer ev197)
    )
)

(:action movesync-activityt-ev229
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev229)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev229))
        (tracepointer ev230)
    )
)

(:action movesync-activityt-ev247
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev247)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev247))
        (tracepointer ev248)
    )
)

(:action movesync-activityt-ev272
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev272)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev272))
        (tracepointer ev273)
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

(:action movesync-activityt-ev341
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev341)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev341))
        (tracepointer ev342)
    )
)

(:action movesync-activityt-ev369
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev369)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev369))
        (tracepointer ev370)
    )
)

(:action movesync-activityt-ev388
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev388)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev388))
        (tracepointer ev389)
    )
)

(:action movesync-activityt-ev399
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev399)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev399))
        (tracepointer ev400)
    )
)

(:action movesync-activityt-ev400
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev400)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev400))
        (tracepointer ev401)
    )
)

(:action movesync-activityt-ev448
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev448)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev448))
        (tracepointer ev449)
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

(:action movesync-activityf-ev7
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev7)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev7))
        (tracepointer ev8)
    )
)

(:action movesync-activityf-ev13
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev13)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev13))
        (tracepointer ev14)
    )
)

(:action movesync-activityf-ev14
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev14)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev14))
        (tracepointer ev15)
    )
)

(:action movesync-activityf-ev18
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev18)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev18))
        (tracepointer ev19)
    )
)

(:action movesync-activityf-ev42
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev42)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev42))
        (tracepointer ev43)
    )
)

(:action movesync-activityf-ev58
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev58)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev58))
        (tracepointer ev59)
    )
)

(:action movesync-activityf-ev62
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev62)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev62))
        (tracepointer ev63)
    )
)

(:action movesync-activityf-ev72
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev72)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev72))
        (tracepointer ev73)
    )
)

(:action movesync-activityf-ev110
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev110)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev110))
        (tracepointer ev111)
    )
)

(:action movesync-activityf-ev111
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev111)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev111))
        (tracepointer ev112)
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

(:action movesync-activityf-ev117
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev117)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev117))
        (tracepointer ev118)
    )
)

(:action movesync-activityf-ev133
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev133)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev133))
        (tracepointer ev134)
    )
)

(:action movesync-activityf-ev141
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev141)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev141))
        (tracepointer ev142)
    )
)

(:action movesync-activityf-ev185
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev185)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev185))
        (tracepointer ev186)
    )
)

(:action movesync-activityf-ev195
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev195)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev195))
        (tracepointer ev196)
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

(:action movesync-activityf-ev227
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev227)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev227))
        (tracepointer ev228)
    )
)

(:action movesync-activityf-ev251
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev251)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev251))
        (tracepointer ev252)
    )
)

(:action movesync-activityf-ev252
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev252)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev252))
        (tracepointer ev253)
    )
)

(:action movesync-activityf-ev290
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev290)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev290))
        (tracepointer ev291)
    )
)

(:action movesync-activityf-ev301
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev301)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev301))
        (tracepointer ev302)
    )
)

(:action movesync-activityf-ev307
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev307)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev307))
        (tracepointer ev308)
    )
)

(:action movesync-activityf-ev313
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev313)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev313))
        (tracepointer ev314)
    )
)

(:action movesync-activityf-ev316
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev316)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev316))
        (tracepointer ev317)
    )
)

(:action movesync-activityf-ev324
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev324)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev324))
        (tracepointer ev325)
    )
)

(:action movesync-activityf-ev325
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev325)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev325))
        (tracepointer ev326)
    )
)

(:action movesync-activityf-ev340
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev340)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev340))
        (tracepointer ev341)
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

(:action movesync-activityf-ev345
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev345)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev345))
        (tracepointer ev346)
    )
)

(:action movesync-activityf-ev347
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev347)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev347))
        (tracepointer ev348)
    )
)

(:action movesync-activityf-ev368
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev368)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev368))
        (tracepointer ev369)
    )
)

(:action movesync-activityf-ev375
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev375)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev375))
        (tracepointer ev376)
    )
)

(:action movesync-activityf-ev382
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev382)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev382))
        (tracepointer ev383)
    )
)

(:action movesync-activityf-ev402
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev402)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev402))
        (tracepointer ev403)
    )
)

(:action movesync-activityf-ev407
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev407)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev407))
        (tracepointer ev408)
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

(:action movesync-activityf-ev423
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev423)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev423))
        (tracepointer ev424)
    )
)

(:action movesync-activityf-ev427
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev427)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev427))
        (tracepointer ev428)
    )
)

(:action movesync-activityf-ev429
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev429)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev429))
        (tracepointer ev430)
    )
)

(:action movesync-activityf-ev433
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev433)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev433))
        (tracepointer ev434)
    )
)

(:action movesync-activityf-ev445
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev445)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev445))
        (tracepointer ev446)
    )
)

(:action movesync-activityf-ev456
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev456)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev456))
        (tracepointer ev457)
    )
)

(:action movesync-activityf-ev466
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev466)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev466))
        (tracepointer ev467)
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

(:action movesync-activityh-ev9
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev9)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev9))
        (tracepointer ev10)
    )
)

(:action movesync-activityh-ev23
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev23)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev23))
        (tracepointer ev24)
    )
)

(:action movesync-activityh-ev31
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev31)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev31))
        (tracepointer ev32)
    )
)

(:action movesync-activityh-ev34
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev34)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev34))
        (tracepointer ev35)
    )
)

(:action movesync-activityh-ev84
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev84)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev84))
        (tracepointer ev85)
    )
)

(:action movesync-activityh-ev101
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev101)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev101))
        (tracepointer ev102)
    )
)

(:action movesync-activityh-ev118
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev118)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev118))
        (tracepointer ev119)
    )
)

(:action movesync-activityh-ev125
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev125)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev125))
        (tracepointer ev126)
    )
)

(:action movesync-activityh-ev151
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev151)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev151))
        (tracepointer ev152)
    )
)

(:action movesync-activityh-ev157
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev157)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev157))
        (tracepointer ev158)
    )
)

(:action movesync-activityh-ev189
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev189)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev189))
        (tracepointer ev190)
    )
)

(:action movesync-activityh-ev212
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev212)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev212))
        (tracepointer ev213)
    )
)

(:action movesync-activityh-ev226
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev226)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev226))
        (tracepointer ev227)
    )
)

(:action movesync-activityh-ev234
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev234)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev234))
        (tracepointer ev235)
    )
)

(:action movesync-activityh-ev262
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev262)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev262))
        (tracepointer ev263)
    )
)

(:action movesync-activityh-ev311
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev311)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev311))
        (tracepointer ev312)
    )
)

(:action movesync-activityh-ev335
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev335)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev335))
        (tracepointer ev336)
    )
)

(:action movesync-activityh-ev412
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev412)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev412))
        (tracepointer ev413)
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

(:action movesync-activityi-ev28
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev28)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev28))
        (tracepointer ev29)
    )
)

(:action movesync-activityi-ev57
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev57)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev57))
        (tracepointer ev58)
    )
)

(:action movesync-activityi-ev91
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev91)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev91))
        (tracepointer ev92)
    )
)

(:action movesync-activityi-ev107
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev107)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev107))
        (tracepointer ev108)
    )
)

(:action movesync-activityi-ev134
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev134)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev134))
        (tracepointer ev135)
    )
)

(:action movesync-activityi-ev164
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev164)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev164))
        (tracepointer ev165)
    )
)

(:action movesync-activityi-ev228
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev228)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev228))
        (tracepointer ev229)
    )
)

(:action movesync-activityi-ev231
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev231)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev231))
        (tracepointer ev232)
    )
)

(:action movesync-activityi-ev232
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev232)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev232))
        (tracepointer ev233)
    )
)

(:action movesync-activityi-ev241
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev241)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev241))
        (tracepointer ev242)
    )
)

(:action movesync-activityi-ev256
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev256)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev256))
        (tracepointer ev257)
    )
)

(:action movesync-activityi-ev285
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev285)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev285))
        (tracepointer ev286)
    )
)

(:action movesync-activityi-ev321
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev321)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev321))
        (tracepointer ev322)
    )
)

(:action movesync-activityi-ev328
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev328)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev328))
        (tracepointer ev329)
    )
)

(:action movesync-activityi-ev333
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev333)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev333))
        (tracepointer ev334)
    )
)

(:action movesync-activityi-ev356
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev356)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev356))
        (tracepointer ev357)
    )
)

(:action movesync-activityi-ev383
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev383)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev383))
        (tracepointer ev384)
    )
)

(:action movesync-activityi-ev390
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev390)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev390))
        (tracepointer ev391)
    )
)

(:action movesync-activityi-ev416
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev416)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev416))
        (tracepointer ev417)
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

(:action movesync-activitym-ev47
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev47)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev47))
        (tracepointer ev48)
    )
)

(:action movesync-activitym-ev61
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev61)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev61))
        (tracepointer ev62)
    )
)

(:action movesync-activitym-ev81
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev81)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev81))
        (tracepointer ev82)
    )
)

(:action movesync-activitym-ev103
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev103)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev103))
        (tracepointer ev104)
    )
)

(:action movesync-activitym-ev126
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev126)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev126))
        (tracepointer ev127)
    )
)

(:action movesync-activitym-ev130
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev130)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev130))
        (tracepointer ev131)
    )
)

(:action movesync-activitym-ev131
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev131)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev131))
        (tracepointer ev132)
    )
)

(:action movesync-activitym-ev152
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev152)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev152))
        (tracepointer ev153)
    )
)

(:action movesync-activitym-ev207
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev207)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev207))
        (tracepointer ev208)
    )
)

(:action movesync-activitym-ev209
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev209)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev209))
        (tracepointer ev210)
    )
)

(:action movesync-activitym-ev266
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev266)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev266))
        (tracepointer ev267)
    )
)

(:action movesync-activitym-ev279
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev279)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev279))
        (tracepointer ev280)
    )
)

(:action movesync-activitym-ev294
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev294)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev294))
        (tracepointer ev295)
    )
)

(:action movesync-activitym-ev308
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev308)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev308))
        (tracepointer ev309)
    )
)

(:action movesync-activitym-ev318
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev318)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev318))
        (tracepointer ev319)
    )
)

(:action movesync-activitym-ev359
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev359)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev359))
        (tracepointer ev360)
    )
)

(:action movesync-activitym-ev389
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev389)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev389))
        (tracepointer ev390)
    )
)

(:action movesync-activitym-ev393
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev393)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev393))
        (tracepointer ev394)
    )
)

(:action movesync-activitym-ev401
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev401)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev401))
        (tracepointer ev402)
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

(:action movesync-activityg-ev6
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev6)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev6))
        (tracepointer ev7)
    )
)

(:action movesync-activityg-ev40
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev40)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev40))
        (tracepointer ev41)
    )
)

(:action movesync-activityg-ev123
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev123)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev123))
        (tracepointer ev124)
    )
)

(:action movesync-activityg-ev168
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev168)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev168))
        (tracepointer ev169)
    )
)

(:action movesync-activityg-ev174
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev174)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev174))
        (tracepointer ev175)
    )
)

(:action movesync-activityg-ev191
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev191)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev191))
        (tracepointer ev192)
    )
)

(:action movesync-activityg-ev193
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev193)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev193))
        (tracepointer ev194)
    )
)

(:action movesync-activityg-ev219
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev219)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev219))
        (tracepointer ev220)
    )
)

(:action movesync-activityg-ev222
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev222)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev222))
        (tracepointer ev223)
    )
)

(:action movesync-activityg-ev243
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev243)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev243))
        (tracepointer ev244)
    )
)

(:action movesync-activityg-ev258
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev258)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev258))
        (tracepointer ev259)
    )
)

(:action movesync-activityg-ev295
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev295)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev295))
        (tracepointer ev296)
    )
)

(:action movesync-activityg-ev306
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
        (token t963)
        (not (tracepointer ev306))
        (tracepointer ev307)
    )
)

(:action movesync-activityg-ev362
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev362)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev362))
        (tracepointer ev363)
    )
)

(:action movesync-activityg-ev367
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev367)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev367))
        (tracepointer ev368)
    )
)

(:action movesync-activityg-ev370
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev370)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev370))
        (tracepointer ev371)
    )
)

(:action movesync-activityg-ev421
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
        (token t963)
        (not (tracepointer ev421))
        (tracepointer ev422)
    )
)

(:action movesync-activityg-ev437
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev437)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev437))
        (tracepointer ev438)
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

(:action movesync-activityq-ev54
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev54)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev54))
        (tracepointer ev55)
    )
)

(:action movesync-activityq-ev59
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev59)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev59))
        (tracepointer ev60)
    )
)

(:action movesync-activityq-ev74
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev74)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev74))
        (tracepointer ev75)
    )
)

(:action movesync-activityq-ev83
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev83)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev83))
        (tracepointer ev84)
    )
)

(:action movesync-activityq-ev179
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev179)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev179))
        (tracepointer ev180)
    )
)

(:action movesync-activityq-ev208
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev208)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev208))
        (tracepointer ev209)
    )
)

(:action movesync-activityq-ev215
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev215)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev215))
        (tracepointer ev216)
    )
)

(:action movesync-activityq-ev268
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev268)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev268))
        (tracepointer ev269)
    )
)

(:action movesync-activityq-ev469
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
        (tracepointer evend)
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

(:action movesync-activitya-ev3
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev3)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev3))
        (tracepointer ev4)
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

(:action movesync-activitya-ev78
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev78)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev78))
        (tracepointer ev79)
    )
)

(:action movesync-activitya-ev89
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev89)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev89))
        (tracepointer ev90)
    )
)

(:action movesync-activitya-ev96
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev96)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev96))
        (tracepointer ev97)
    )
)

(:action movesync-activitya-ev105
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev105)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev105))
        (tracepointer ev106)
    )
)

(:action movesync-activitya-ev143
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev143)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev143))
        (tracepointer ev144)
    )
)

(:action movesync-activitya-ev144
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev144)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev144))
        (tracepointer ev145)
    )
)

(:action movesync-activitya-ev158
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev158)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev158))
        (tracepointer ev159)
    )
)

(:action movesync-activitya-ev166
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev166)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev166))
        (tracepointer ev167)
    )
)

(:action movesync-activitya-ev180
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev180)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev180))
        (tracepointer ev181)
    )
)

(:action movesync-activitya-ev190
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev190)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev190))
        (tracepointer ev191)
    )
)

(:action movesync-activitya-ev192
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev192)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev192))
        (tracepointer ev193)
    )
)

(:action movesync-activitya-ev233
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev233)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev233))
        (tracepointer ev234)
    )
)

(:action movesync-activitya-ev271
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev271)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev271))
        (tracepointer ev272)
    )
)

(:action movesync-activitya-ev275
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev275)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev275))
        (tracepointer ev276)
    )
)

(:action movesync-activitya-ev297
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev297)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev297))
        (tracepointer ev298)
    )
)

(:action movesync-activitya-ev336
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev336)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev336))
        (tracepointer ev337)
    )
)

(:action movesync-activitya-ev350
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev350)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev350))
        (tracepointer ev351)
    )
)

(:action movesync-activitya-ev353
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev353)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev353))
        (tracepointer ev354)
    )
)

(:action movesync-activitya-ev358
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev358)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev358))
        (tracepointer ev359)
    )
)

(:action movesync-activitya-ev409
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev409)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev409))
        (tracepointer ev410)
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

(:action movesync-activitya-ev464
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev464)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev464))
        (tracepointer ev465)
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

(:action movesync-activityp-ev68
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev68)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev68))
        (tracepointer ev69)
    )
)

(:action movesync-activityp-ev88
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev88)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev88))
        (tracepointer ev89)
    )
)

(:action movesync-activityp-ev90
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev90)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev90))
        (tracepointer ev91)
    )
)

(:action movesync-activityp-ev106
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev106)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev106))
        (tracepointer ev107)
    )
)

(:action movesync-activityp-ev124
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev124)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev124))
        (tracepointer ev125)
    )
)

(:action movesync-activityp-ev142
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev142)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev142))
        (tracepointer ev143)
    )
)

(:action movesync-activityp-ev154
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev154)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev154))
        (tracepointer ev155)
    )
)

(:action movesync-activityp-ev187
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev187)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev187))
        (tracepointer ev188)
    )
)

(:action movesync-activityp-ev201
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev201)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev201))
        (tracepointer ev202)
    )
)

(:action movesync-activityp-ev211
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev211)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev211))
        (tracepointer ev212)
    )
)

(:action movesync-activityp-ev240
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev240)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev240))
        (tracepointer ev241)
    )
)

(:action movesync-activityp-ev289
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev289)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev289))
        (tracepointer ev290)
    )
)

(:action movesync-activityp-ev371
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev371)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev371))
        (tracepointer ev372)
    )
)

(:action movesync-activityp-ev377
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev377)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev377))
        (tracepointer ev378)
    )
)

(:action movesync-activityp-ev381
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev381)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev381))
        (tracepointer ev382)
    )
)

(:action movesync-activityp-ev396
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev396)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev396))
        (tracepointer ev397)
    )
)

(:action movesync-activityp-ev411
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev411)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev411))
        (tracepointer ev412)
    )
)

(:action movesync-activityp-ev418
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev418)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev418))
        (tracepointer ev419)
    )
)

(:action movesync-activityp-ev425
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev425)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev425))
        (tracepointer ev426)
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

(:action movesync-activityc-ev1
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev1)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev1))
        (tracepointer ev2)
    )
)

(:action movesync-activityc-ev4
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev4)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev4))
        (tracepointer ev5)
    )
)

(:action movesync-activityc-ev32
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev32)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev32))
        (tracepointer ev33)
    )
)

(:action movesync-activityc-ev45
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev45)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev45))
        (tracepointer ev46)
    )
)

(:action movesync-activityc-ev48
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev48)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev48))
        (tracepointer ev49)
    )
)

(:action movesync-activityc-ev60
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev60)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev60))
        (tracepointer ev61)
    )
)

(:action movesync-activityc-ev63
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev63)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev63))
        (tracepointer ev64)
    )
)

(:action movesync-activityc-ev67
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev67)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev67))
        (tracepointer ev68)
    )
)

(:action movesync-activityc-ev77
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev77)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev77))
        (tracepointer ev78)
    )
)

(:action movesync-activityc-ev92
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev92)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev92))
        (tracepointer ev93)
    )
)

(:action movesync-activityc-ev95
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev95)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev95))
        (tracepointer ev96)
    )
)

(:action movesync-activityc-ev109
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev109)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev109))
        (tracepointer ev110)
    )
)

(:action movesync-activityc-ev153
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev153)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev153))
        (tracepointer ev154)
    )
)

(:action movesync-activityc-ev159
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev159)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev159))
        (tracepointer ev160)
    )
)

(:action movesync-activityc-ev171
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev171)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev171))
        (tracepointer ev172)
    )
)

(:action movesync-activityc-ev178
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev178)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev178))
        (tracepointer ev179)
    )
)

(:action movesync-activityc-ev198
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev198)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev198))
        (tracepointer ev199)
    )
)

(:action movesync-activityc-ev217
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev217)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev217))
        (tracepointer ev218)
    )
)

(:action movesync-activityc-ev224
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev224)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev224))
        (tracepointer ev225)
    )
)

(:action movesync-activityc-ev259
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev259)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev259))
        (tracepointer ev260)
    )
)

(:action movesync-activityc-ev267
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev267)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev267))
        (tracepointer ev268)
    )
)

(:action movesync-activityc-ev276
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev276)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev276))
        (tracepointer ev277)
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

(:action movesync-activityc-ev296
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev296)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev296))
        (tracepointer ev297)
    )
)

(:action movesync-activityc-ev298
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev298)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev298))
        (tracepointer ev299)
    )
)

(:action movesync-activityc-ev323
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev323)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev323))
        (tracepointer ev324)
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

(:action movesync-activityc-ev352
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev352)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev352))
        (tracepointer ev353)
    )
)

(:action movesync-activityc-ev355
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev355)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev355))
        (tracepointer ev356)
    )
)

(:action movesync-activityc-ev366
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev366)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev366))
        (tracepointer ev367)
    )
)

(:action movesync-activityc-ev372
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev372)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev372))
        (tracepointer ev373)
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

(:action movesync-activityc-ev397
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev397)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev397))
        (tracepointer ev398)
    )
)

(:action movesync-activityc-ev408
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev408)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev408))
        (tracepointer ev409)
    )
)

(:action movesync-activityc-ev413
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev413)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev413))
        (tracepointer ev414)
    )
)

(:action movesync-activityc-ev428
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev428)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev428))
        (tracepointer ev429)
    )
)

(:action movesync-activityc-ev431
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev431)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev431))
        (tracepointer ev432)
    )
)

(:action movesync-activityc-ev434
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev434)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev434))
        (tracepointer ev435)
    )
)

(:action movesync-activityc-ev438
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev438)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev438))
        (tracepointer ev439)
    )
)

(:action movesync-activityc-ev444
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev444)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev444))
        (tracepointer ev445)
    )
)

(:action movesync-activityc-ev446
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev446)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev446))
        (tracepointer ev447)
    )
)

(:action movesync-activityc-ev459
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev459)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev459))
        (tracepointer ev460)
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

(:action movesync-activityn-ev12
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev12)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev12))
        (tracepointer ev13)
    )
)

(:action movesync-activityn-ev22
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev22)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev22))
        (tracepointer ev23)
    )
)

(:action movesync-activityn-ev50
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev50)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev50))
        (tracepointer ev51)
    )
)

(:action movesync-activityn-ev85
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev85)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev85))
        (tracepointer ev86)
    )
)

(:action movesync-activityn-ev116
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev116)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev116))
        (tracepointer ev117)
    )
)

(:action movesync-activityn-ev155
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev155)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev155))
        (tracepointer ev156)
    )
)

(:action movesync-activityn-ev213
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev213)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev213))
        (tracepointer ev214)
    )
)

(:action movesync-activityn-ev248
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev248)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev248))
        (tracepointer ev249)
    )
)

(:action movesync-activityn-ev293
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev293)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev293))
        (tracepointer ev294)
    )
)

(:action movesync-activityn-ev300
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev300)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev300))
        (tracepointer ev301)
    )
)

(:action movesync-activityn-ev302
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev302)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev302))
        (tracepointer ev303)
    )
)

(:action movesync-activityn-ev314
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev314)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev314))
        (tracepointer ev315)
    )
)

(:action movesync-activityn-ev331
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev331)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev331))
        (tracepointer ev332)
    )
)

(:action movesync-activityn-ev361
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev361)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev361))
        (tracepointer ev362)
    )
)

(:action movesync-activityn-ev378
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev378)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev378))
        (tracepointer ev379)
    )
)

(:action movesync-activityn-ev420
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev420)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev420))
        (tracepointer ev421)
    )
)

(:action movesync-activityn-ev430
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev430)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev430))
        (tracepointer ev431)
    )
)

(:action movesync-activityn-ev447
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev447)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev447))
        (tracepointer ev448)
    )
)

(:action movesync-activityn-ev451
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev451)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev451))
        (tracepointer ev452)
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

(:action movesync-activityl-ev21
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev21)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev21))
        (tracepointer ev22)
    )
)

(:action movesync-activityl-ev29
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev29)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev29))
        (tracepointer ev30)
    )
)

(:action movesync-activityl-ev102
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev102)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev102))
        (tracepointer ev103)
    )
)

(:action movesync-activityl-ev108
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev108)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev108))
        (tracepointer ev109)
    )
)

(:action movesync-activityl-ev127
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev127)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev127))
        (tracepointer ev128)
    )
)

(:action movesync-activityl-ev165
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev165)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev165))
        (tracepointer ev166)
    )
)

(:action movesync-activityl-ev218
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev218)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev218))
        (tracepointer ev219)
    )
)

(:action movesync-activityl-ev221
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev221)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev221))
        (tracepointer ev222)
    )
)

(:action movesync-activityl-ev225
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev225)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev225))
        (tracepointer ev226)
    )
)

(:action movesync-activityl-ev250
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev250)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev250))
        (tracepointer ev251)
    )
)

(:action movesync-activityl-ev273
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev273)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev273))
        (tracepointer ev274)
    )
)

(:action movesync-activityl-ev283
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev283)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev283))
        (tracepointer ev284)
    )
)

(:action movesync-activityl-ev334
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev334)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev334))
        (tracepointer ev335)
    )
)

(:action movesync-activityl-ev343
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev343)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev343))
        (tracepointer ev344)
    )
)

(:action movesync-activityl-ev386
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev386)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev386))
        (tracepointer ev387)
    )
)

(:action movesync-activityl-ev426
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev426)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev426))
        (tracepointer ev427)
    )
)

(:action movesync-activityl-ev442
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev442)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev442))
        (tracepointer ev443)
    )
)

(:action movesync-activityl-ev468
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev468)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev468))
        (tracepointer ev469)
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

(:action movesync-activityd-ev5
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev5)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev5))
        (tracepointer ev6)
    )
)

(:action movesync-activityd-ev16
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev16)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev16))
        (tracepointer ev17)
    )
)

(:action movesync-activityd-ev26
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev26)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev26))
        (tracepointer ev27)
    )
)

(:action movesync-activityd-ev38
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev38)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev38))
        (tracepointer ev39)
    )
)

(:action movesync-activityd-ev43
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev43)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev43))
        (tracepointer ev44)
    )
)

(:action movesync-activityd-ev69
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev69)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev69))
        (tracepointer ev70)
    )
)

(:action movesync-activityd-ev70
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev70)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev70))
        (tracepointer ev71)
    )
)

(:action movesync-activityd-ev82
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev82)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev82))
        (tracepointer ev83)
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

(:action movesync-activityd-ev129
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev129)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev129))
        (tracepointer ev130)
    )
)

(:action movesync-activityd-ev132
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev132)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev132))
        (tracepointer ev133)
    )
)

(:action movesync-activityd-ev138
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev138)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev138))
        (tracepointer ev139)
    )
)

(:action movesync-activityd-ev139
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev139)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev139))
        (tracepointer ev140)
    )
)

(:action movesync-activityd-ev146
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev146)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev146))
        (tracepointer ev147)
    )
)

(:action movesync-activityd-ev150
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev150)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev150))
        (tracepointer ev151)
    )
)

(:action movesync-activityd-ev160
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev160)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev160))
        (tracepointer ev161)
    )
)

(:action movesync-activityd-ev161
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev161)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev161))
        (tracepointer ev162)
    )
)

(:action movesync-activityd-ev163
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev163)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev163))
        (tracepointer ev164)
    )
)

(:action movesync-activityd-ev181
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev181)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev181))
        (tracepointer ev182)
    )
)

(:action movesync-activityd-ev184
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev184)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev184))
        (tracepointer ev185)
    )
)

(:action movesync-activityd-ev188
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev188)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev188))
        (tracepointer ev189)
    )
)

(:action movesync-activityd-ev199
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev199)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev199))
        (tracepointer ev200)
    )
)

(:action movesync-activityd-ev200
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev200)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev200))
        (tracepointer ev201)
    )
)

(:action movesync-activityd-ev230
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev230)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev230))
        (tracepointer ev231)
    )
)

(:action movesync-activityd-ev236
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev236)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev236))
        (tracepointer ev237)
    )
)

(:action movesync-activityd-ev254
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev254)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev254))
        (tracepointer ev255)
    )
)

(:action movesync-activityd-ev255
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev255)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev255))
        (tracepointer ev256)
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

(:action movesync-activityd-ev261
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev261)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev261))
        (tracepointer ev262)
    )
)

(:action movesync-activityd-ev286
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev286)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev286))
        (tracepointer ev287)
    )
)

(:action movesync-activityd-ev288
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev288)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev288))
        (tracepointer ev289)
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

(:action movesync-activityd-ev305
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev305)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev305))
        (tracepointer ev306)
    )
)

(:action movesync-activityd-ev309
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev309)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev309))
        (tracepointer ev310)
    )
)

(:action movesync-activityd-ev312
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev312)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev312))
        (tracepointer ev313)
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

(:action movesync-activityd-ev379
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev379)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev379))
        (tracepointer ev380)
    )
)

(:action movesync-activityd-ev380
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev380)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev380))
        (tracepointer ev381)
    )
)

(:action movesync-activityd-ev384
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev384)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev384))
        (tracepointer ev385)
    )
)

(:action movesync-activityd-ev392
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev392)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev392))
        (tracepointer ev393)
    )
)

(:action movesync-activityd-ev424
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev424)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev424))
        (tracepointer ev425)
    )
)

(:action movesync-activityd-ev452
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev452)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev452))
        (tracepointer ev453)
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

(:action movesync-activityr-ev39
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev39)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev39))
        (tracepointer ev40)
    )
)

(:action movesync-activityr-ev172
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev172)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev172))
        (tracepointer ev173)
    )
)

(:action movesync-activityr-ev214
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev214)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev214))
        (tracepointer ev215)
    )
)

(:action movesync-activityr-ev270
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev270)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev270))
        (tracepointer ev271)
    )
)

(:action movesync-activityr-ev462
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev462)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev462))
        (tracepointer ev463)
    )
)

(:action movesync-activityr-ev463
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev463)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev463))
        (tracepointer ev464)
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

(:action movesync-activityk-ev2
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev2)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev2))
        (tracepointer ev3)
    )
)

(:action movesync-activityk-ev19
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev19)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev19))
        (tracepointer ev20)
    )
)

(:action movesync-activityk-ev35
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev35)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev35))
        (tracepointer ev36)
    )
)

(:action movesync-activityk-ev56
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev56)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev56))
        (tracepointer ev57)
    )
)

(:action movesync-activityk-ev73
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev73)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev73))
        (tracepointer ev74)
    )
)

(:action movesync-activityk-ev114
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev114)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev114))
        (tracepointer ev115)
    )
)

(:action movesync-activityk-ev137
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev137)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev137))
        (tracepointer ev138)
    )
)

(:action movesync-activityk-ev182
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev182)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev182))
        (tracepointer ev183)
    )
)

(:action movesync-activityk-ev203
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev203)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev203))
        (tracepointer ev204)
    )
)

(:action movesync-activityk-ev216
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev216)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev216))
        (tracepointer ev217)
    )
)

(:action movesync-activityk-ev253
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev253)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev253))
        (tracepointer ev254)
    )
)

(:action movesync-activityk-ev277
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev277)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev277))
        (tracepointer ev278)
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

(:action movesync-activityk-ev354
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev354)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev354))
        (tracepointer ev355)
    )
)

(:action movesync-activityk-ev360
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev360)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev360))
        (tracepointer ev361)
    )
)

(:action movesync-activityk-ev394
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev394)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev394))
        (tracepointer ev395)
    )
)

(:action movesync-activityk-ev436
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev436)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev436))
        (tracepointer ev437)
    )
)

(:action movesync-activityk-ev439
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev439)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev439))
        (tracepointer ev440)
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

(:action movesync-activityj-ev20
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev20)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev20))
        (tracepointer ev21)
    )
)

(:action movesync-activityj-ev41
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev41)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev41))
        (tracepointer ev42)
    )
)

(:action movesync-activityj-ev121
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev121)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev121))
        (tracepointer ev122)
    )
)

(:action movesync-activityj-ev140
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev140)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev140))
        (tracepointer ev141)
    )
)

(:action movesync-activityj-ev145
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev145)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev145))
        (tracepointer ev146)
    )
)

(:action movesync-activityj-ev147
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev147)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev147))
        (tracepointer ev148)
    )
)

(:action movesync-activityj-ev167
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev167)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev167))
        (tracepointer ev168)
    )
)

(:action movesync-activityj-ev183
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev183)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev183))
        (tracepointer ev184)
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

(:action movesync-activityj-ev237
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev237)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev237))
        (tracepointer ev238)
    )
)

(:action movesync-activityj-ev238
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev238)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev238))
        (tracepointer ev239)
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

(:action movesync-activityj-ev315
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev315)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev315))
        (tracepointer ev316)
    )
)

(:action movesync-activityj-ev332
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev332)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev332))
        (tracepointer ev333)
    )
)

(:action movesync-activityj-ev351
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev351)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev351))
        (tracepointer ev352)
    )
)

(:action movesync-activityj-ev403
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev403)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev403))
        (tracepointer ev404)
    )
)

(:action movesync-activityj-ev410
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev410)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev410))
        (tracepointer ev411)
    )
)

(:action movesync-activityj-ev449
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev449)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev449))
        (tracepointer ev450)
    )
)

(:action movesync-activityj-ev458
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev458)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev458))
        (tracepointer ev459)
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

(:action movesync-activitye-ev10
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev10)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev10))
        (tracepointer ev11)
    )
)

(:action movesync-activitye-ev15
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev15)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev15))
        (tracepointer ev16)
    )
)

(:action movesync-activitye-ev25
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev25)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev25))
        (tracepointer ev26)
    )
)

(:action movesync-activitye-ev30
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev30)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev30))
        (tracepointer ev31)
    )
)

(:action movesync-activitye-ev37
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev37)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev37))
        (tracepointer ev38)
    )
)

(:action movesync-activitye-ev49
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev49)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev49))
        (tracepointer ev50)
    )
)

(:action movesync-activitye-ev51
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev51)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev51))
        (tracepointer ev52)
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

(:action movesync-activitye-ev75
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev75)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev75))
        (tracepointer ev76)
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

(:action movesync-activitye-ev104
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev104)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev104))
        (tracepointer ev105)
    )
)

(:action movesync-activitye-ev128
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev128)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev128))
        (tracepointer ev129)
    )
)

(:action movesync-activitye-ev135
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev135)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev135))
        (tracepointer ev136)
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

(:action movesync-activitye-ev162
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev162)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev162))
        (tracepointer ev163)
    )
)

(:action movesync-activitye-ev169
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev169)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev169))
        (tracepointer ev170)
    )
)

(:action movesync-activitye-ev173
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev173)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev173))
        (tracepointer ev174)
    )
)

(:action movesync-activitye-ev186
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev186)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev186))
        (tracepointer ev187)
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

(:action movesync-activitye-ev210
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev210)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev210))
        (tracepointer ev211)
    )
)

(:action movesync-activitye-ev220
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev220)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev220))
        (tracepointer ev221)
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

(:action movesync-activitye-ev242
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev242)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev242))
        (tracepointer ev243)
    )
)

(:action movesync-activitye-ev244
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev244)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev244))
        (tracepointer ev245)
    )
)

(:action movesync-activitye-ev245
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev245)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev245))
        (tracepointer ev246)
    )
)

(:action movesync-activitye-ev257
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev257)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev257))
        (tracepointer ev258)
    )
)

(:action movesync-activitye-ev278
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev278)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev278))
        (tracepointer ev279)
    )
)

(:action movesync-activitye-ev280
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev280)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev280))
        (tracepointer ev281)
    )
)

(:action movesync-activitye-ev299
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev299)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev299))
        (tracepointer ev300)
    )
)

(:action movesync-activitye-ev330
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev330)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev330))
        (tracepointer ev331)
    )
)

(:action movesync-activitye-ev342
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev342)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev342))
        (tracepointer ev343)
    )
)

(:action movesync-activitye-ev346
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev346)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev346))
        (tracepointer ev347)
    )
)

(:action movesync-activitye-ev348
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev348)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev348))
        (tracepointer ev349)
    )
)

(:action movesync-activitye-ev363
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev363)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev363))
        (tracepointer ev364)
    )
)

(:action movesync-activitye-ev365
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev365)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev365))
        (tracepointer ev366)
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

(:action movesync-activitye-ev387
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev387)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev387))
        (tracepointer ev388)
    )
)

(:action movesync-activitye-ev391
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev391)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev391))
        (tracepointer ev392)
    )
)

(:action movesync-activitye-ev405
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev405)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev405))
        (tracepointer ev406)
    )
)

(:action movesync-activitye-ev432
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev432)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev432))
        (tracepointer ev433)
    )
)

(:action movesync-activitye-ev440
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev440)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev440))
        (tracepointer ev441)
    )
)

(:action movesync-activitye-ev457
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev457)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev457))
        (tracepointer ev458)
    )
)

(:action movesync-activitye-ev461
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev461)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev461))
        (tracepointer ev462)
    )
)

(:action movesync-activitye-ev467
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev467)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev467))
        (tracepointer ev468)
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

(:action moveinthelog-activityc-ev1-ev2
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

(:action moveinthelog-activityk-ev2-ev3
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

(:action moveinthelog-activitya-ev3-ev4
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

(:action moveinthelog-activityc-ev4-ev5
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

(:action moveinthelog-activityd-ev5-ev6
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

(:action moveinthelog-activityg-ev6-ev7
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

(:action moveinthelog-activityf-ev7-ev8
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

(:action moveinthelog-activityb-ev8-ev9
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

(:action moveinthelog-activityh-ev9-ev10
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

(:action moveinthelog-activitye-ev10-ev11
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

(:action moveinthelog-activityt-ev11-ev12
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

(:action moveinthelog-activityn-ev12-ev13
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

(:action moveinthelog-activityf-ev13-ev14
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

(:action moveinthelog-activityf-ev14-ev15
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

(:action moveinthelog-activitye-ev15-ev16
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

(:action moveinthelog-activityd-ev16-ev17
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

(:action moveinthelog-activityu-ev17-ev18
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

(:action moveinthelog-activityf-ev18-ev19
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

(:action moveinthelog-activityk-ev19-ev20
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

(:action moveinthelog-activityj-ev20-ev21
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

(:action moveinthelog-activityl-ev21-ev22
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

(:action moveinthelog-activityn-ev22-ev23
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

(:action moveinthelog-activityh-ev23-ev24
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

(:action moveinthelog-activityt-ev24-ev25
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

(:action moveinthelog-activitye-ev25-ev26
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

(:action moveinthelog-activityd-ev26-ev27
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

(:action moveinthelog-activityo-ev27-ev28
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

(:action moveinthelog-activityi-ev28-ev29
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

(:action moveinthelog-activityl-ev29-ev30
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

(:action moveinthelog-activitye-ev30-ev31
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

(:action moveinthelog-activityh-ev31-ev32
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

(:action moveinthelog-activityc-ev32-ev33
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

(:action moveinthelog-activityo-ev33-ev34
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

(:action moveinthelog-activityh-ev34-ev35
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

(:action moveinthelog-activityk-ev35-ev36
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

(:action moveinthelog-activityb-ev36-ev37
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

(:action moveinthelog-activitye-ev37-ev38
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

(:action moveinthelog-activityd-ev38-ev39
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

(:action moveinthelog-activityr-ev39-ev40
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

(:action moveinthelog-activityg-ev40-ev41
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

(:action moveinthelog-activityj-ev41-ev42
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

(:action moveinthelog-activityf-ev42-ev43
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

(:action moveinthelog-activityd-ev43-ev44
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

(:action moveinthelog-activityt-ev44-ev45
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

(:action moveinthelog-activityc-ev45-ev46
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

(:action moveinthelog-activityu-ev46-ev47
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

(:action moveinthelog-activitym-ev47-ev48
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

(:action moveinthelog-activityc-ev48-ev49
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

(:action moveinthelog-activitye-ev49-ev50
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

(:action moveinthelog-activityn-ev50-ev51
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

(:action moveinthelog-activitye-ev51-ev52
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

(:action moveinthelog-activityo-ev52-ev53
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

(:action moveinthelog-activityt-ev53-ev54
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

(:action moveinthelog-activityq-ev54-ev55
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

(:action moveinthelog-activityu-ev55-ev56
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

(:action moveinthelog-activityk-ev56-ev57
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

(:action moveinthelog-activityi-ev57-ev58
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

(:action moveinthelog-activityf-ev58-ev59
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

(:action moveinthelog-activityq-ev59-ev60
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

(:action moveinthelog-activityc-ev60-ev61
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

(:action moveinthelog-activitym-ev61-ev62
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

(:action moveinthelog-activityf-ev62-ev63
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

(:action moveinthelog-activityc-ev63-ev64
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

(:action moveinthelog-activityb-ev64-ev65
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

(:action moveinthelog-activityo-ev66-ev67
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

(:action moveinthelog-activityc-ev67-ev68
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

(:action moveinthelog-activityp-ev68-ev69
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

(:action moveinthelog-activityd-ev69-ev70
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

(:action moveinthelog-activityd-ev70-ev71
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

(:action moveinthelog-activityf-ev72-ev73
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

(:action moveinthelog-activityk-ev73-ev74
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

(:action moveinthelog-activityq-ev74-ev75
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

(:action moveinthelog-activitye-ev75-ev76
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

(:action moveinthelog-activityt-ev76-ev77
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

(:action moveinthelog-activityc-ev77-ev78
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

(:action moveinthelog-activitya-ev78-ev79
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

(:action moveinthelog-activityb-ev79-ev80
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

(:action moveinthelog-activityo-ev80-ev81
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

(:action moveinthelog-activitym-ev81-ev82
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

(:action moveinthelog-activityd-ev82-ev83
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

(:action moveinthelog-activityq-ev83-ev84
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

(:action moveinthelog-activityh-ev84-ev85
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

(:action moveinthelog-activityn-ev85-ev86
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

(:action moveinthelog-activityb-ev87-ev88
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

(:action moveinthelog-activityp-ev88-ev89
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

(:action moveinthelog-activitya-ev89-ev90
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

(:action moveinthelog-activityp-ev90-ev91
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

(:action moveinthelog-activityi-ev91-ev92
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

(:action moveinthelog-activityc-ev92-ev93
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

(:action moveinthelog-activityu-ev93-ev94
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

(:action moveinthelog-activityc-ev95-ev96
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

(:action moveinthelog-activitya-ev96-ev97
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

(:action moveinthelog-activityo-ev97-ev98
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

(:action moveinthelog-activityu-ev99-ev100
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

(:action moveinthelog-activityt-ev100-ev101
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

(:action moveinthelog-activityh-ev101-ev102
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

(:action moveinthelog-activityl-ev102-ev103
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

(:action moveinthelog-activitym-ev103-ev104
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

(:action moveinthelog-activitye-ev104-ev105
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

(:action moveinthelog-activitya-ev105-ev106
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

(:action moveinthelog-activityp-ev106-ev107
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

(:action moveinthelog-activityi-ev107-ev108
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

(:action moveinthelog-activityl-ev108-ev109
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

(:action moveinthelog-activityc-ev109-ev110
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

(:action moveinthelog-activityf-ev110-ev111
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

(:action moveinthelog-activityf-ev111-ev112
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

(:action moveinthelog-activitys-ev113-ev114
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

(:action moveinthelog-activityk-ev114-ev115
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

(:action moveinthelog-activitys-ev115-ev116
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

(:action moveinthelog-activityn-ev116-ev117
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

(:action moveinthelog-activityf-ev117-ev118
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

(:action moveinthelog-activityh-ev118-ev119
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

(:action moveinthelog-activityb-ev119-ev120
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

(:action moveinthelog-activityo-ev120-ev121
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

(:action moveinthelog-activityj-ev121-ev122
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

(:action moveinthelog-activityu-ev122-ev123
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

(:action moveinthelog-activityg-ev123-ev124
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

(:action moveinthelog-activityp-ev124-ev125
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

(:action moveinthelog-activityh-ev125-ev126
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

(:action moveinthelog-activitym-ev126-ev127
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

(:action moveinthelog-activityl-ev127-ev128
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

(:action moveinthelog-activitye-ev128-ev129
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

(:action moveinthelog-activityd-ev129-ev130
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

(:action moveinthelog-activitym-ev130-ev131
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

(:action moveinthelog-activitym-ev131-ev132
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

(:action moveinthelog-activityd-ev132-ev133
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

(:action moveinthelog-activityf-ev133-ev134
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

(:action moveinthelog-activityi-ev134-ev135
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

(:action moveinthelog-activitye-ev135-ev136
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

(:action moveinthelog-activityk-ev137-ev138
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

(:action moveinthelog-activityd-ev138-ev139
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

(:action moveinthelog-activityd-ev139-ev140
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

(:action moveinthelog-activityj-ev140-ev141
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

(:action moveinthelog-activityf-ev141-ev142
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

(:action moveinthelog-activityp-ev142-ev143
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

(:action moveinthelog-activitya-ev143-ev144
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

(:action moveinthelog-activitya-ev144-ev145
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

(:action moveinthelog-activityj-ev145-ev146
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

(:action moveinthelog-activityd-ev146-ev147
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

(:action moveinthelog-activityj-ev147-ev148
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

(:action moveinthelog-activityo-ev148-ev149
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

(:action moveinthelog-activityb-ev149-ev150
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

(:action moveinthelog-activityd-ev150-ev151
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

(:action moveinthelog-activityh-ev151-ev152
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

(:action moveinthelog-activitym-ev152-ev153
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

(:action moveinthelog-activityc-ev153-ev154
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

(:action moveinthelog-activityp-ev154-ev155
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

(:action moveinthelog-activityn-ev155-ev156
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

(:action moveinthelog-activityt-ev156-ev157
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

(:action moveinthelog-activityh-ev157-ev158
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

(:action moveinthelog-activitya-ev158-ev159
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

(:action moveinthelog-activityc-ev159-ev160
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

(:action moveinthelog-activityd-ev160-ev161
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

(:action moveinthelog-activityd-ev161-ev162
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

(:action moveinthelog-activitye-ev162-ev163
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

(:action moveinthelog-activityd-ev163-ev164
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

(:action moveinthelog-activityi-ev164-ev165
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

(:action moveinthelog-activityl-ev165-ev166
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

(:action moveinthelog-activitya-ev166-ev167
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

(:action moveinthelog-activityj-ev167-ev168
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

(:action moveinthelog-activityg-ev168-ev169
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

(:action moveinthelog-activitye-ev169-ev170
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

(:action moveinthelog-activityb-ev170-ev171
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

(:action moveinthelog-activityc-ev171-ev172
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

(:action moveinthelog-activityr-ev172-ev173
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

(:action moveinthelog-activitye-ev173-ev174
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

(:action moveinthelog-activityg-ev174-ev175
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

(:action moveinthelog-activityo-ev175-ev176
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

(:action moveinthelog-activityb-ev176-ev177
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

(:action moveinthelog-activityt-ev177-ev178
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

(:action moveinthelog-activityc-ev178-ev179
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

(:action moveinthelog-activityq-ev179-ev180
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

(:action moveinthelog-activitya-ev180-ev181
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

(:action moveinthelog-activityd-ev181-ev182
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

(:action moveinthelog-activityk-ev182-ev183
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

(:action moveinthelog-activityj-ev183-ev184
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

(:action moveinthelog-activityd-ev184-ev185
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

(:action moveinthelog-activityf-ev185-ev186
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

(:action moveinthelog-activitye-ev186-ev187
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

(:action moveinthelog-activityp-ev187-ev188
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

(:action moveinthelog-activityd-ev188-ev189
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

(:action moveinthelog-activityh-ev189-ev190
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

(:action moveinthelog-activitya-ev190-ev191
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

(:action moveinthelog-activityg-ev191-ev192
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

(:action moveinthelog-activitya-ev192-ev193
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

(:action moveinthelog-activityg-ev193-ev194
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

(:action moveinthelog-activityf-ev195-ev196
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

(:action moveinthelog-activityt-ev196-ev197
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

(:action moveinthelog-activityc-ev198-ev199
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

(:action moveinthelog-activityd-ev199-ev200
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

(:action moveinthelog-activityd-ev200-ev201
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

(:action moveinthelog-activityp-ev201-ev202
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

(:action moveinthelog-activityb-ev202-ev203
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

(:action moveinthelog-activityk-ev203-ev204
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

(:action moveinthelog-activityo-ev205-ev206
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

(:action moveinthelog-activityb-ev206-ev207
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

(:action moveinthelog-activitym-ev207-ev208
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

(:action moveinthelog-activityq-ev208-ev209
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

(:action moveinthelog-activitym-ev209-ev210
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

(:action moveinthelog-activitye-ev210-ev211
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

(:action moveinthelog-activityp-ev211-ev212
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

(:action moveinthelog-activityh-ev212-ev213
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

(:action moveinthelog-activityn-ev213-ev214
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

(:action moveinthelog-activityr-ev214-ev215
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

(:action moveinthelog-activityq-ev215-ev216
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

(:action moveinthelog-activityk-ev216-ev217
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

(:action moveinthelog-activityc-ev217-ev218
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

(:action moveinthelog-activityl-ev218-ev219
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

(:action moveinthelog-activityg-ev219-ev220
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

(:action moveinthelog-activitye-ev220-ev221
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

(:action moveinthelog-activityl-ev221-ev222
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

(:action moveinthelog-activityg-ev222-ev223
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

(:action moveinthelog-activityu-ev223-ev224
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

(:action moveinthelog-activityc-ev224-ev225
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

(:action moveinthelog-activityl-ev225-ev226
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

(:action moveinthelog-activityh-ev226-ev227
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

(:action moveinthelog-activityf-ev227-ev228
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

(:action moveinthelog-activityi-ev228-ev229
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

(:action moveinthelog-activityt-ev229-ev230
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

(:action moveinthelog-activityd-ev230-ev231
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

(:action moveinthelog-activityi-ev231-ev232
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

(:action moveinthelog-activityi-ev232-ev233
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

(:action moveinthelog-activitya-ev233-ev234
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

(:action moveinthelog-activityh-ev234-ev235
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

(:action moveinthelog-activityd-ev236-ev237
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

(:action moveinthelog-activityj-ev237-ev238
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

(:action moveinthelog-activityj-ev238-ev239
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

(:action moveinthelog-activityo-ev239-ev240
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

(:action moveinthelog-activityp-ev240-ev241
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

(:action moveinthelog-activityi-ev241-ev242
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

(:action moveinthelog-activitye-ev242-ev243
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

(:action moveinthelog-activityg-ev243-ev244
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

(:action moveinthelog-activitye-ev244-ev245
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

(:action moveinthelog-activitye-ev245-ev246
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

(:action moveinthelog-activityb-ev246-ev247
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

(:action moveinthelog-activityt-ev247-ev248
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

(:action moveinthelog-activityn-ev248-ev249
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

(:action moveinthelog-activityu-ev249-ev250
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

(:action moveinthelog-activityl-ev250-ev251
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

(:action moveinthelog-activityf-ev251-ev252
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

(:action moveinthelog-activityf-ev252-ev253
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

(:action moveinthelog-activityk-ev253-ev254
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

(:action moveinthelog-activityd-ev254-ev255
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

(:action moveinthelog-activityd-ev255-ev256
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

(:action moveinthelog-activityi-ev256-ev257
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

(:action moveinthelog-activitye-ev257-ev258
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

(:action moveinthelog-activityg-ev258-ev259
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

(:action moveinthelog-activityc-ev259-ev260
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

(:action moveinthelog-activityd-ev261-ev262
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

(:action moveinthelog-activityh-ev262-ev263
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

(:action moveinthelog-activityo-ev263-ev264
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

(:action moveinthelog-activityu-ev264-ev265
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

(:action moveinthelog-activitym-ev266-ev267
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

(:action moveinthelog-activityc-ev267-ev268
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

(:action moveinthelog-activityq-ev268-ev269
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

(:action moveinthelog-activityb-ev269-ev270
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

(:action moveinthelog-activityr-ev270-ev271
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

(:action moveinthelog-activitya-ev271-ev272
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

(:action moveinthelog-activityt-ev272-ev273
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

(:action moveinthelog-activityl-ev273-ev274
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

(:action moveinthelog-activityu-ev274-ev275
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

(:action moveinthelog-activitya-ev275-ev276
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

(:action moveinthelog-activityc-ev276-ev277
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

(:action moveinthelog-activityk-ev277-ev278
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

(:action moveinthelog-activitye-ev278-ev279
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

(:action moveinthelog-activitym-ev279-ev280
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

(:action moveinthelog-activitye-ev280-ev281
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

(:action moveinthelog-activityb-ev282-ev283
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

(:action moveinthelog-activityl-ev283-ev284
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

(:action moveinthelog-activityi-ev285-ev286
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

(:action moveinthelog-activityd-ev286-ev287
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

(:action moveinthelog-activityu-ev287-ev288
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

(:action moveinthelog-activityd-ev288-ev289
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

(:action moveinthelog-activityp-ev289-ev290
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

(:action moveinthelog-activityf-ev290-ev291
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

(:action moveinthelog-activityu-ev291-ev292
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

(:action moveinthelog-activityn-ev293-ev294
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

(:action moveinthelog-activitym-ev294-ev295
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

(:action moveinthelog-activityg-ev295-ev296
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

(:action moveinthelog-activityc-ev296-ev297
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

(:action moveinthelog-activitya-ev297-ev298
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

(:action moveinthelog-activityc-ev298-ev299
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

(:action moveinthelog-activitye-ev299-ev300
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

(:action moveinthelog-activityn-ev300-ev301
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

(:action moveinthelog-activityf-ev301-ev302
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

(:action moveinthelog-activityn-ev302-ev303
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

(:action moveinthelog-activitys-ev304-ev305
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

(:action moveinthelog-activityd-ev305-ev306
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

(:action moveinthelog-activityg-ev306-ev307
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

(:action moveinthelog-activityf-ev307-ev308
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

(:action moveinthelog-activitym-ev308-ev309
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

(:action moveinthelog-activityd-ev309-ev310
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

(:action moveinthelog-activityb-ev310-ev311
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

(:action moveinthelog-activityh-ev311-ev312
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

(:action moveinthelog-activityd-ev312-ev313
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

(:action moveinthelog-activityf-ev313-ev314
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

(:action moveinthelog-activityn-ev314-ev315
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

(:action moveinthelog-activityj-ev315-ev316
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

(:action moveinthelog-activityf-ev316-ev317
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

(:action moveinthelog-activityo-ev317-ev318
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

(:action moveinthelog-activitym-ev318-ev319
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

(:action moveinthelog-activityi-ev321-ev322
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

(:action moveinthelog-activityu-ev322-ev323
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

(:action moveinthelog-activityc-ev323-ev324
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

(:action moveinthelog-activityf-ev324-ev325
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

(:action moveinthelog-activityf-ev325-ev326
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

(:action moveinthelog-activityo-ev327-ev328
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

(:action moveinthelog-activityi-ev328-ev329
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

(:action moveinthelog-activitye-ev330-ev331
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

(:action moveinthelog-activityn-ev331-ev332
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

(:action moveinthelog-activityj-ev332-ev333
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

(:action moveinthelog-activityi-ev333-ev334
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

(:action moveinthelog-activityl-ev334-ev335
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

(:action moveinthelog-activityh-ev335-ev336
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

(:action moveinthelog-activitya-ev336-ev337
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

(:action moveinthelog-activityb-ev337-ev338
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

(:action moveinthelog-activityb-ev338-ev339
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

(:action moveinthelog-activityf-ev340-ev341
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

(:action moveinthelog-activityt-ev341-ev342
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

(:action moveinthelog-activitye-ev342-ev343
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

(:action moveinthelog-activityl-ev343-ev344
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

(:action moveinthelog-activityf-ev345-ev346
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

(:action moveinthelog-activitye-ev346-ev347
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

(:action moveinthelog-activityf-ev347-ev348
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

(:action moveinthelog-activitye-ev348-ev349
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

(:action moveinthelog-activityo-ev349-ev350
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

(:action moveinthelog-activitya-ev350-ev351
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

(:action moveinthelog-activityj-ev351-ev352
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

(:action moveinthelog-activityc-ev352-ev353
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

(:action moveinthelog-activitya-ev353-ev354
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

(:action moveinthelog-activityk-ev354-ev355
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

(:action moveinthelog-activityc-ev355-ev356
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

(:action moveinthelog-activityi-ev356-ev357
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

(:action moveinthelog-activitya-ev358-ev359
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

(:action moveinthelog-activitym-ev359-ev360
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

(:action moveinthelog-activityk-ev360-ev361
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

(:action moveinthelog-activityn-ev361-ev362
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

(:action moveinthelog-activityg-ev362-ev363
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

(:action moveinthelog-activitye-ev363-ev364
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

(:action moveinthelog-activityb-ev364-ev365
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

(:action moveinthelog-activitye-ev365-ev366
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

(:action moveinthelog-activityc-ev366-ev367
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

(:action moveinthelog-activityg-ev367-ev368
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

(:action moveinthelog-activityf-ev368-ev369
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

(:action moveinthelog-activityt-ev369-ev370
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

(:action moveinthelog-activityg-ev370-ev371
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

(:action moveinthelog-activityp-ev371-ev372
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

(:action moveinthelog-activityc-ev372-ev373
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

(:action moveinthelog-activityb-ev374-ev375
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

(:action moveinthelog-activityf-ev375-ev376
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

(:action moveinthelog-activityp-ev377-ev378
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

(:action moveinthelog-activityn-ev378-ev379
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

(:action moveinthelog-activityd-ev379-ev380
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

(:action moveinthelog-activityd-ev380-ev381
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

(:action moveinthelog-activityp-ev381-ev382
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

(:action moveinthelog-activityf-ev382-ev383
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

(:action moveinthelog-activityi-ev383-ev384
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

(:action moveinthelog-activityd-ev384-ev385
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

(:action moveinthelog-activityu-ev385-ev386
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

(:action moveinthelog-activityl-ev386-ev387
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

(:action moveinthelog-activitye-ev387-ev388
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

(:action moveinthelog-activityt-ev388-ev389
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

(:action moveinthelog-activitym-ev389-ev390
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

(:action moveinthelog-activityi-ev390-ev391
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

(:action moveinthelog-activitye-ev391-ev392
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

(:action moveinthelog-activityd-ev392-ev393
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

(:action moveinthelog-activitym-ev393-ev394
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

(:action moveinthelog-activityk-ev394-ev395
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

(:action moveinthelog-activityb-ev395-ev396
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

(:action moveinthelog-activityp-ev396-ev397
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

(:action moveinthelog-activityc-ev397-ev398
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

(:action moveinthelog-activityu-ev398-ev399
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

(:action moveinthelog-activityt-ev399-ev400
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

(:action moveinthelog-activityt-ev400-ev401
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

(:action moveinthelog-activitym-ev401-ev402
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

(:action moveinthelog-activityf-ev402-ev403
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

(:action moveinthelog-activityj-ev403-ev404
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

(:action moveinthelog-activityo-ev404-ev405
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

(:action moveinthelog-activitye-ev405-ev406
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

(:action moveinthelog-activityb-ev406-ev407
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

(:action moveinthelog-activityf-ev407-ev408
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

(:action moveinthelog-activityc-ev408-ev409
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

(:action moveinthelog-activitya-ev409-ev410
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

(:action moveinthelog-activityj-ev410-ev411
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

(:action moveinthelog-activityp-ev411-ev412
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

(:action moveinthelog-activityh-ev412-ev413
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

(:action moveinthelog-activityc-ev413-ev414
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

(:action moveinthelog-activityo-ev414-ev415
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

(:action moveinthelog-activityu-ev415-ev416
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

(:action moveinthelog-activityi-ev416-ev417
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

(:action moveinthelog-activityo-ev417-ev418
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

(:action moveinthelog-activityp-ev418-ev419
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

(:action moveinthelog-activityu-ev419-ev420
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

(:action moveinthelog-activityn-ev420-ev421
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

(:action moveinthelog-activityg-ev421-ev422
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

(:action moveinthelog-activityf-ev423-ev424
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

(:action moveinthelog-activityd-ev424-ev425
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

(:action moveinthelog-activityp-ev425-ev426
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

(:action moveinthelog-activityl-ev426-ev427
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

(:action moveinthelog-activityf-ev427-ev428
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

(:action moveinthelog-activityc-ev428-ev429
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

(:action moveinthelog-activityf-ev429-ev430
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

(:action moveinthelog-activityn-ev430-ev431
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

(:action moveinthelog-activityc-ev431-ev432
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

(:action moveinthelog-activitye-ev432-ev433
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

(:action moveinthelog-activityf-ev433-ev434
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

(:action moveinthelog-activityc-ev434-ev435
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

(:action moveinthelog-activityb-ev435-ev436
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

(:action moveinthelog-activityk-ev436-ev437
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

(:action moveinthelog-activityg-ev437-ev438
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

(:action moveinthelog-activityc-ev438-ev439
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

(:action moveinthelog-activityk-ev439-ev440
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

(:action moveinthelog-activitye-ev440-ev441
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

(:action moveinthelog-activityl-ev442-ev443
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

(:action moveinthelog-activityc-ev444-ev445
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

(:action moveinthelog-activityf-ev445-ev446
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

(:action moveinthelog-activityc-ev446-ev447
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

(:action moveinthelog-activityn-ev447-ev448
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

(:action moveinthelog-activityt-ev448-ev449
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

(:action moveinthelog-activityj-ev449-ev450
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

(:action moveinthelog-activitys-ev450-ev451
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

(:action moveinthelog-activityn-ev451-ev452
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

(:action moveinthelog-activityd-ev452-ev453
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

(:action moveinthelog-activityb-ev455-ev456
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

(:action moveinthelog-activityf-ev456-ev457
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

(:action moveinthelog-activitye-ev457-ev458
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

(:action moveinthelog-activityj-ev458-ev459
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

(:action moveinthelog-activityc-ev459-ev460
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

(:action moveinthelog-activityb-ev460-ev461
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

(:action moveinthelog-activitye-ev461-ev462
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

(:action moveinthelog-activityr-ev462-ev463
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

(:action moveinthelog-activityr-ev463-ev464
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

(:action moveinthelog-activitya-ev464-ev465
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

(:action moveinthelog-activityo-ev465-ev466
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

(:action moveinthelog-activityf-ev466-ev467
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

(:action moveinthelog-activitye-ev467-ev468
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

(:action moveinthelog-activityl-ev468-ev469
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

(:action moveinthelog-activityq-ev469-evend
    :parameters ()
    :precondition
    (and
        (tracepointer ev469)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev469))
        (tracepointer evend)
        (increase (total-cost) 1)
    )
)

)
