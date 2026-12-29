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
(:action movesync-activityo-ev37
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev37)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev37))
        (tracepointer ev38)
    )
)

(:action movesync-activityo-ev56
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev56)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev56))
        (tracepointer ev57)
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

(:action movesync-activityo-ev118
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev118)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev118))
        (tracepointer ev119)
    )
)

(:action movesync-activityo-ev119
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev119)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev119))
        (tracepointer ev120)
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

(:action movesync-activityo-ev130
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev130)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev130))
        (tracepointer ev131)
    )
)

(:action movesync-activityo-ev150
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev150)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev150))
        (tracepointer ev151)
    )
)

(:action movesync-activityo-ev166
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev166)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev166))
        (tracepointer ev167)
    )
)

(:action movesync-activityo-ev216
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev216)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev216))
        (tracepointer ev217)
    )
)

(:action movesync-activityo-ev261
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev261)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev261))
        (tracepointer ev262)
    )
)

(:action movesync-activityo-ev262
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev262)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev262))
        (tracepointer ev263)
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

(:action movesync-activityu-ev13
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev13)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev13))
        (tracepointer ev14)
    )
)

(:action movesync-activityu-ev42
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev42)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev42))
        (tracepointer ev43)
    )
)

(:action movesync-activityu-ev60
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev60)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev60))
        (tracepointer ev61)
    )
)

(:action movesync-activityu-ev73
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev73)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev73))
        (tracepointer ev74)
    )
)

(:action movesync-activityu-ev79
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev79)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev79))
        (tracepointer ev80)
    )
)

(:action movesync-activityu-ev86
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev86)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev86))
        (tracepointer ev87)
    )
)

(:action movesync-activityu-ev97
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev97)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev97))
        (tracepointer ev98)
    )
)

(:action movesync-activityu-ev204
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev204)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev204))
        (tracepointer ev205)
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

(:action movesync-activityu-ev226
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev226)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev226))
        (tracepointer ev227)
    )
)

(:action movesync-activityu-ev234
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev234)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev234))
        (tracepointer ev235)
    )
)

(:action movesync-activityu-ev238
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev238)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev238))
        (tracepointer ev239)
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

(:action movesync-activityb-ev11
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev11)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev11))
        (tracepointer ev12)
    )
)

(:action movesync-activityb-ev41
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev41)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev41))
        (tracepointer ev42)
    )
)

(:action movesync-activityb-ev62
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev62)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev62))
        (tracepointer ev63)
    )
)

(:action movesync-activityb-ev68
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev68)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev68))
        (tracepointer ev69)
    )
)

(:action movesync-activityb-ev70
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev70)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev70))
        (tracepointer ev71)
    )
)

(:action movesync-activityb-ev108
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev108)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev108))
        (tracepointer ev109)
    )
)

(:action movesync-activityb-ev122
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev122)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev122))
        (tracepointer ev123)
    )
)

(:action movesync-activityb-ev132
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev132)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev132))
        (tracepointer ev133)
    )
)

(:action movesync-activityb-ev140
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev140)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev140))
        (tracepointer ev141)
    )
)

(:action movesync-activityb-ev144
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev144)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev144))
        (tracepointer ev145)
    )
)

(:action movesync-activityb-ev164
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev164)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev164))
        (tracepointer ev165)
    )
)

(:action movesync-activityb-ev177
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
        (token t924)
        (not (tracepointer ev177))
        (tracepointer ev178)
    )
)

(:action movesync-activityb-ev184
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev184)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev184))
        (tracepointer ev185)
    )
)

(:action movesync-activityb-ev227
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev227)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev227))
        (tracepointer ev228)
    )
)

(:action movesync-activityb-ev241
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev241)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev241))
        (tracepointer ev242)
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

(:action movesync-activitys-ev152
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev152)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev152))
        (tracepointer ev153)
    )
)

(:action movesync-activitys-ev160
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

(:action movesync-activitys-ev200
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

(:action movesync-activitys-ev211
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev211)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev211))
        (tracepointer ev212)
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

(:action movesync-activityt-ev31
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev31)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev31))
        (tracepointer ev32)
    )
)

(:action movesync-activityt-ev51
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev51)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev51))
        (tracepointer ev52)
    )
)

(:action movesync-activityt-ev87
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev87)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev87))
        (tracepointer ev88)
    )
)

(:action movesync-activityt-ev98
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev98)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev98))
        (tracepointer ev99)
    )
)

(:action movesync-activityt-ev146
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev146)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev146))
        (tracepointer ev147)
    )
)

(:action movesync-activityt-ev192
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev192)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev192))
        (tracepointer ev193)
    )
)

(:action movesync-activityt-ev210
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev210)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev210))
        (tracepointer ev211)
    )
)

(:action movesync-activityt-ev215
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev215)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev215))
        (tracepointer ev216)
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

(:action movesync-activityf-ev9
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev9)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev9))
        (tracepointer ev10)
    )
)

(:action movesync-activityf-ev27
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev27)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev27))
        (tracepointer ev28)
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

(:action movesync-activityf-ev61
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev61)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev61))
        (tracepointer ev62)
    )
)

(:action movesync-activityf-ev64
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev64)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev64))
        (tracepointer ev65)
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

(:action movesync-activityf-ev76
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev76)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev76))
        (tracepointer ev77)
    )
)

(:action movesync-activityf-ev85
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev85)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev85))
        (tracepointer ev86)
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

(:action movesync-activityf-ev124
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev124)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev124))
        (tracepointer ev125)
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

(:action movesync-activityf-ev126
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev126)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev126))
        (tracepointer ev127)
    )
)

(:action movesync-activityf-ev131
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev131)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev131))
        (tracepointer ev132)
    )
)

(:action movesync-activityf-ev134
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev134)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev134))
        (tracepointer ev135)
    )
)

(:action movesync-activityf-ev138
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev138)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev138))
        (tracepointer ev139)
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

(:action movesync-activityf-ev170
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev170)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev170))
        (tracepointer ev171)
    )
)

(:action movesync-activityf-ev174
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev174)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev174))
        (tracepointer ev175)
    )
)

(:action movesync-activityf-ev196
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev196)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev196))
        (tracepointer ev197)
    )
)

(:action movesync-activityf-ev213
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev213)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev213))
        (tracepointer ev214)
    )
)

(:action movesync-activityf-ev218
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev218)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev218))
        (tracepointer ev219)
    )
)

(:action movesync-activityf-ev233
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev233)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev233))
        (tracepointer ev234)
    )
)

(:action movesync-activityf-ev239
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev239)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev239))
        (tracepointer ev240)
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

(:action movesync-activityh-ev3
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev3)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev3))
        (tracepointer ev4)
    )
)

(:action movesync-activityh-ev5
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev5)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev5))
        (tracepointer ev6)
    )
)

(:action movesync-activityh-ev50
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev50)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev50))
        (tracepointer ev51)
    )
)

(:action movesync-activityh-ev94
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev94)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev94))
        (tracepointer ev95)
    )
)

(:action movesync-activityh-ev99
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev99)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev99))
        (tracepointer ev100)
    )
)

(:action movesync-activityh-ev117
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev117)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev117))
        (tracepointer ev118)
    )
)

(:action movesync-activityh-ev129
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev129)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev129))
        (tracepointer ev130)
    )
)

(:action movesync-activityh-ev155
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev155)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev155))
        (tracepointer ev156)
    )
)

(:action movesync-activityh-ev168
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev168)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev168))
        (tracepointer ev169)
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

(:action movesync-activityh-ev251
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev251)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev251))
        (tracepointer ev252)
    )
)

(:action movesync-activityh-ev253
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev253)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev253))
        (tracepointer ev254)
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

(:action movesync-activityi-ev16
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev16)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev16))
        (tracepointer ev17)
    )
)

(:action movesync-activityi-ev20
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev20)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev20))
        (tracepointer ev21)
    )
)

(:action movesync-activityi-ev30
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev30)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev30))
        (tracepointer ev31)
    )
)

(:action movesync-activityi-ev32
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev32)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev32))
        (tracepointer ev33)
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

(:action movesync-activityi-ev116
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev116)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev116))
        (tracepointer ev117)
    )
)

(:action movesync-activityi-ev121
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev121)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev121))
        (tracepointer ev122)
    )
)

(:action movesync-activityi-ev156
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev156)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev156))
        (tracepointer ev157)
    )
)

(:action movesync-activityi-ev163
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev163)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev163))
        (tracepointer ev164)
    )
)

(:action movesync-activityi-ev175
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev175)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev175))
        (tracepointer ev176)
    )
)

(:action movesync-activityi-ev186
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev186)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev186))
        (tracepointer ev187)
    )
)

(:action movesync-activityi-ev206
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev206)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev206))
        (tracepointer ev207)
    )
)

(:action movesync-activityi-ev224
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev224)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev224))
        (tracepointer ev225)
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

(:action movesync-activitym-ev2
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev2)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev2))
        (tracepointer ev3)
    )
)

(:action movesync-activitym-ev12
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev12)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev12))
        (tracepointer ev13)
    )
)

(:action movesync-activitym-ev22
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev22)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev22))
        (tracepointer ev23)
    )
)

(:action movesync-activitym-ev71
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev71)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev71))
        (tracepointer ev72)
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

(:action movesync-activitym-ev83
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev83)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev83))
        (tracepointer ev84)
    )
)

(:action movesync-activitym-ev148
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev148)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev148))
        (tracepointer ev149)
    )
)

(:action movesync-activitym-ev162
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev162)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev162))
        (tracepointer ev163)
    )
)

(:action movesync-activitym-ev225
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev225)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev225))
        (tracepointer ev226)
    )
)

(:action movesync-activitym-ev229
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev229)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev229))
        (tracepointer ev230)
    )
)

(:action movesync-activitym-ev248
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev248)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev248))
        (tracepointer ev249)
    )
)

(:action movesync-activitym-ev255
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev255)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev255))
        (tracepointer ev256)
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

(:action movesync-activityg-ev25
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev25)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev25))
        (tracepointer ev26)
    )
)

(:action movesync-activityg-ev45
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev45)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev45))
        (tracepointer ev46)
    )
)

(:action movesync-activityg-ev46
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev46)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev46))
        (tracepointer ev47)
    )
)

(:action movesync-activityg-ev65
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev65)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev65))
        (tracepointer ev66)
    )
)

(:action movesync-activityg-ev84
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev84)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev84))
        (tracepointer ev85)
    )
)

(:action movesync-activityg-ev135
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev135)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev135))
        (tracepointer ev136)
    )
)

(:action movesync-activityg-ev176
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
        (token t963)
        (not (tracepointer ev176))
        (tracepointer ev177)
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

(:action movesync-activityg-ev209
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev209)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev209))
        (tracepointer ev210)
    )
)

(:action movesync-activityg-ev214
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev214)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev214))
        (tracepointer ev215)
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

(:action movesync-activityq-ev69
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev69)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev69))
        (tracepointer ev70)
    )
)

(:action movesync-activityq-ev181
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev181)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev181))
        (tracepointer ev182)
    )
)

(:action movesync-activityq-ev190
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

(:action movesync-activityq-ev201
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev201)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev201))
        (tracepointer ev202)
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

(:action movesync-activitya-ev29
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev29)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev29))
        (tracepointer ev30)
    )
)

(:action movesync-activitya-ev67
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev67)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev67))
        (tracepointer ev68)
    )
)

(:action movesync-activitya-ev101
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev101)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev101))
        (tracepointer ev102)
    )
)

(:action movesync-activitya-ev102
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev102)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev102))
        (tracepointer ev103)
    )
)

(:action movesync-activitya-ev110
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev110)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev110))
        (tracepointer ev111)
    )
)

(:action movesync-activitya-ev112
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev112)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev112))
        (tracepointer ev113)
    )
)

(:action movesync-activitya-ev165
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev165)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev165))
        (tracepointer ev166)
    )
)

(:action movesync-activitya-ev173
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev173)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev173))
        (tracepointer ev174)
    )
)

(:action movesync-activitya-ev182
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev182)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev182))
        (tracepointer ev183)
    )
)

(:action movesync-activitya-ev223
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev223)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev223))
        (tracepointer ev224)
    )
)

(:action movesync-activitya-ev230
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev230)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev230))
        (tracepointer ev231)
    )
)

(:action movesync-activitya-ev237
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev237)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev237))
        (tracepointer ev238)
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

(:action movesync-activityp-ev17
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev17)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev17))
        (tracepointer ev18)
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

(:action movesync-activityp-ev178
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev178)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev178))
        (tracepointer ev179)
    )
)

(:action movesync-activityp-ev219
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev219)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev219))
        (tracepointer ev220)
    )
)

(:action movesync-activityp-ev222
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev222)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev222))
        (tracepointer ev223)
    )
)

(:action movesync-activityp-ev228
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev228)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev228))
        (tracepointer ev229)
    )
)

(:action movesync-activityp-ev244
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev244)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev244))
        (tracepointer ev245)
    )
)

(:action movesync-activityp-ev257
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev257)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev257))
        (tracepointer ev258)
    )
)

(:action movesync-activityp-ev263
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev263)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev263))
        (tracepointer ev264)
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

(:action movesync-activityc-ev24
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev24)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev24))
        (tracepointer ev25)
    )
)

(:action movesync-activityc-ev40
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev40)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev40))
        (tracepointer ev41)
    )
)

(:action movesync-activityc-ev47
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev47)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev47))
        (tracepointer ev48)
    )
)

(:action movesync-activityc-ev49
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev49)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev49))
        (tracepointer ev50)
    )
)

(:action movesync-activityc-ev54
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev54)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev54))
        (tracepointer ev55)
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

(:action movesync-activityc-ev93
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev93)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev93))
        (tracepointer ev94)
    )
)

(:action movesync-activityc-ev100
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev100)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev100))
        (tracepointer ev101)
    )
)

(:action movesync-activityc-ev105
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev105)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev105))
        (tracepointer ev106)
    )
)

(:action movesync-activityc-ev113
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev113)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev113))
        (tracepointer ev114)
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

(:action movesync-activityc-ev141
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev141)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev141))
        (tracepointer ev142)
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

(:action movesync-activityc-ev187
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev187)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev187))
        (tracepointer ev188)
    )
)

(:action movesync-activityc-ev199
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev199)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev199))
        (tracepointer ev200)
    )
)

(:action movesync-activityc-ev231
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev231)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev231))
        (tracepointer ev232)
    )
)

(:action movesync-activityc-ev235
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev235)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev235))
        (tracepointer ev236)
    )
)

(:action movesync-activityc-ev243
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev243)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev243))
        (tracepointer ev244)
    )
)

(:action movesync-activityc-ev249
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev249)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev249))
        (tracepointer ev250)
    )
)

(:action movesync-activityc-ev256
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev256)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev256))
        (tracepointer ev257)
    )
)

(:action movesync-activityc-ev264
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev264)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev264))
        (tracepointer ev265)
    )
)

(:action movesync-activityc-ev265
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev265)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev265))
        (tracepointer evend)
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

(:action movesync-activityn-ev96
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev96)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev96))
        (tracepointer ev97)
    )
)

(:action movesync-activityn-ev123
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev123)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev123))
        (tracepointer ev124)
    )
)

(:action movesync-activityn-ev142
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev142)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev142))
        (tracepointer ev143)
    )
)

(:action movesync-activityn-ev149
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev149)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev149))
        (tracepointer ev150)
    )
)

(:action movesync-activityn-ev158
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev158)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev158))
        (tracepointer ev159)
    )
)

(:action movesync-activityn-ev167
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev167)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev167))
        (tracepointer ev168)
    )
)

(:action movesync-activityn-ev179
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev179)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev179))
        (tracepointer ev180)
    )
)

(:action movesync-activityn-ev189
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev189)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev189))
        (tracepointer ev190)
    )
)

(:action movesync-activityn-ev203
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev203)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev203))
        (tracepointer ev204)
    )
)

(:action movesync-activityn-ev250
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev250)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev250))
        (tracepointer ev251)
    )
)

(:action movesync-activityn-ev260
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev260)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev260))
        (tracepointer ev261)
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

(:action movesync-activityl-ev19
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev19)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev19))
        (tracepointer ev20)
    )
)

(:action movesync-activityl-ev33
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev33)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev33))
        (tracepointer ev34)
    )
)

(:action movesync-activityl-ev39
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev39)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev39))
        (tracepointer ev40)
    )
)

(:action movesync-activityl-ev59
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev59)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev59))
        (tracepointer ev60)
    )
)

(:action movesync-activityl-ev88
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev88)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev88))
        (tracepointer ev89)
    )
)

(:action movesync-activityl-ev191
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev191)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev191))
        (tracepointer ev192)
    )
)

(:action movesync-activityl-ev193
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev193)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev193))
        (tracepointer ev194)
    )
)

(:action movesync-activityl-ev198
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev198)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev198))
        (tracepointer ev199)
    )
)

(:action movesync-activityl-ev207
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev207)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev207))
        (tracepointer ev208)
    )
)

(:action movesync-activityl-ev232
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev232)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev232))
        (tracepointer ev233)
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

(:action movesync-activityd-ev8
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev8)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev8))
        (tracepointer ev9)
    )
)

(:action movesync-activityd-ev18
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev18)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev18))
        (tracepointer ev19)
    )
)

(:action movesync-activityd-ev23
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev23)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev23))
        (tracepointer ev24)
    )
)

(:action movesync-activityd-ev36
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev36)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev36))
        (tracepointer ev37)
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

(:action movesync-activityd-ev44
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev44)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev44))
        (tracepointer ev45)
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

(:action movesync-activityd-ev63
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev63)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev63))
        (tracepointer ev64)
    )
)

(:action movesync-activityd-ev80
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev80)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev80))
        (tracepointer ev81)
    )
)

(:action movesync-activityd-ev104
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev104)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev104))
        (tracepointer ev105)
    )
)

(:action movesync-activityd-ev109
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev109)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev109))
        (tracepointer ev110)
    )
)

(:action movesync-activityd-ev133
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev133)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev133))
        (tracepointer ev134)
    )
)

(:action movesync-activityd-ev136
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev136)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev136))
        (tracepointer ev137)
    )
)

(:action movesync-activityd-ev143
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev143)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev143))
        (tracepointer ev144)
    )
)

(:action movesync-activityd-ev151
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev151)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev151))
        (tracepointer ev152)
    )
)

(:action movesync-activityd-ev154
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev154)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev154))
        (tracepointer ev155)
    )
)

(:action movesync-activityd-ev171
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev171)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev171))
        (tracepointer ev172)
    )
)

(:action movesync-activityd-ev172
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev172)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev172))
        (tracepointer ev173)
    )
)

(:action movesync-activityd-ev194
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev194)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev194))
        (tracepointer ev195)
    )
)

(:action movesync-activityd-ev212
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev212)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev212))
        (tracepointer ev213)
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

(:action movesync-activityd-ev252
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev252)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev252))
        (tracepointer ev253)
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

(:action movesync-activityr-ev14
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev14)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev14))
        (tracepointer ev15)
    )
)

(:action movesync-activityr-ev153
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev153)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev153))
        (tracepointer ev154)
    )
)

(:action movesync-activityr-ev169
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev169)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev169))
        (tracepointer ev170)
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

(:action movesync-activityk-ev4
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev4)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev4))
        (tracepointer ev5)
    )
)

(:action movesync-activityk-ev34
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev34)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev34))
        (tracepointer ev35)
    )
)

(:action movesync-activityk-ev107
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev107)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev107))
        (tracepointer ev108)
    )
)

(:action movesync-activityk-ev127
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev127)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev127))
        (tracepointer ev128)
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

(:action movesync-activityk-ev147
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev147)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev147))
        (tracepointer ev148)
    )
)

(:action movesync-activityk-ev180
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev180)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev180))
        (tracepointer ev181)
    )
)

(:action movesync-activityk-ev240
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev240)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev240))
        (tracepointer ev241)
    )
)

(:action movesync-activityk-ev247
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev247)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev247))
        (tracepointer ev248)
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

(:action movesync-activityj-ev21
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev21)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev21))
        (tracepointer ev22)
    )
)

(:action movesync-activityj-ev28
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev28)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev28))
        (tracepointer ev29)
    )
)

(:action movesync-activityj-ev52
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev52)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev52))
        (tracepointer ev53)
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

(:action movesync-activityj-ev91
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev91)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev91))
        (tracepointer ev92)
    )
)

(:action movesync-activityj-ev159
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev159)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev159))
        (tracepointer ev160)
    )
)

(:action movesync-activityj-ev197
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev197)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev197))
        (tracepointer ev198)
    )
)

(:action movesync-activityj-ev205
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev205)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev205))
        (tracepointer ev206)
    )
)

(:action movesync-activityj-ev221
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev221)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev221))
        (tracepointer ev222)
    )
)

(:action movesync-activityj-ev242
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev242)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev242))
        (tracepointer ev243)
    )
)

(:action movesync-activityj-ev254
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev254)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev254))
        (tracepointer ev255)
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

(:action movesync-activitye-ev7
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev7)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev7))
        (tracepointer ev8)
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

(:action movesync-activitye-ev35
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev35)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev35))
        (tracepointer ev36)
    )
)

(:action movesync-activitye-ev43
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev43)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev43))
        (tracepointer ev44)
    )
)

(:action movesync-activitye-ev48
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev48)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev48))
        (tracepointer ev49)
    )
)

(:action movesync-activitye-ev53
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev53)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev53))
        (tracepointer ev54)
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

(:action movesync-activitye-ev82
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev82)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev82))
        (tracepointer ev83)
    )
)

(:action movesync-activitye-ev89
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev89)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev89))
        (tracepointer ev90)
    )
)

(:action movesync-activitye-ev92
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev92)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev92))
        (tracepointer ev93)
    )
)

(:action movesync-activitye-ev95
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev95)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev95))
        (tracepointer ev96)
    )
)

(:action movesync-activitye-ev103
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev103)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev103))
        (tracepointer ev104)
    )
)

(:action movesync-activitye-ev115
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev115)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev115))
        (tracepointer ev116)
    )
)

(:action movesync-activitye-ev137
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev137)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev137))
        (tracepointer ev138)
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

(:action movesync-activitye-ev183
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev183)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev183))
        (tracepointer ev184)
    )
)

(:action movesync-activitye-ev188
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev188)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev188))
        (tracepointer ev189)
    )
)

(:action movesync-activitye-ev195
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev195)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev195))
        (tracepointer ev196)
    )
)

(:action movesync-activitye-ev202
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev202)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev202))
        (tracepointer ev203)
    )
)

(:action movesync-activitye-ev208
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev208)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev208))
        (tracepointer ev209)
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

(:action movesync-activitye-ev259
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev259)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev259))
        (tracepointer ev260)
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

(:action moveinthelog-activitym-ev2-ev3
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

(:action moveinthelog-activityh-ev3-ev4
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

(:action moveinthelog-activityk-ev4-ev5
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

(:action moveinthelog-activityh-ev5-ev6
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

(:action moveinthelog-activitye-ev7-ev8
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

(:action moveinthelog-activityd-ev8-ev9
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

(:action moveinthelog-activityf-ev9-ev10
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

(:action moveinthelog-activityb-ev11-ev12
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

(:action moveinthelog-activitym-ev12-ev13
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

(:action moveinthelog-activityu-ev13-ev14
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

(:action moveinthelog-activityr-ev14-ev15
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

(:action moveinthelog-activityi-ev16-ev17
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

(:action moveinthelog-activityp-ev17-ev18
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

(:action moveinthelog-activityd-ev18-ev19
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

(:action moveinthelog-activityl-ev19-ev20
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

(:action moveinthelog-activityi-ev20-ev21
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

(:action moveinthelog-activityj-ev21-ev22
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

(:action moveinthelog-activitym-ev22-ev23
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

(:action moveinthelog-activityd-ev23-ev24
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

(:action moveinthelog-activityc-ev24-ev25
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

(:action moveinthelog-activityg-ev25-ev26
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

(:action moveinthelog-activityf-ev27-ev28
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

(:action moveinthelog-activityj-ev28-ev29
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

(:action moveinthelog-activitya-ev29-ev30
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

(:action moveinthelog-activityi-ev30-ev31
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

(:action moveinthelog-activityt-ev31-ev32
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

(:action moveinthelog-activityi-ev32-ev33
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

(:action moveinthelog-activityl-ev33-ev34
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

(:action moveinthelog-activityk-ev34-ev35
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

(:action moveinthelog-activitye-ev35-ev36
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

(:action moveinthelog-activityd-ev36-ev37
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

(:action moveinthelog-activityo-ev37-ev38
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

(:action moveinthelog-activityl-ev39-ev40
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

(:action moveinthelog-activityc-ev40-ev41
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

(:action moveinthelog-activityb-ev41-ev42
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

(:action moveinthelog-activityu-ev42-ev43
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

(:action moveinthelog-activitye-ev43-ev44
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

(:action moveinthelog-activityd-ev44-ev45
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

(:action moveinthelog-activityg-ev45-ev46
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

(:action moveinthelog-activityg-ev46-ev47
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

(:action moveinthelog-activityc-ev47-ev48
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

(:action moveinthelog-activitye-ev48-ev49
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

(:action moveinthelog-activityc-ev49-ev50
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

(:action moveinthelog-activityh-ev50-ev51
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

(:action moveinthelog-activityt-ev51-ev52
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

(:action moveinthelog-activityj-ev52-ev53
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

(:action moveinthelog-activitye-ev53-ev54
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

(:action moveinthelog-activityc-ev54-ev55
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

(:action moveinthelog-activityo-ev56-ev57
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

(:action moveinthelog-activityl-ev59-ev60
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

(:action moveinthelog-activityu-ev60-ev61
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

(:action moveinthelog-activityf-ev61-ev62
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

(:action moveinthelog-activityb-ev62-ev63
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

(:action moveinthelog-activityd-ev63-ev64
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

(:action moveinthelog-activityf-ev64-ev65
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

(:action moveinthelog-activityg-ev65-ev66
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

(:action moveinthelog-activitya-ev67-ev68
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

(:action moveinthelog-activityb-ev68-ev69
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

(:action moveinthelog-activityq-ev69-ev70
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

(:action moveinthelog-activityb-ev70-ev71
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

(:action moveinthelog-activitym-ev71-ev72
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

(:action moveinthelog-activityu-ev73-ev74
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

(:action moveinthelog-activityf-ev76-ev77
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

(:action moveinthelog-activityu-ev79-ev80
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

(:action moveinthelog-activityd-ev80-ev81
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

(:action moveinthelog-activitye-ev82-ev83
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

(:action moveinthelog-activitym-ev83-ev84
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

(:action moveinthelog-activityg-ev84-ev85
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

(:action moveinthelog-activityf-ev85-ev86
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

(:action moveinthelog-activityu-ev86-ev87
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

(:action moveinthelog-activityt-ev87-ev88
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

(:action moveinthelog-activityl-ev88-ev89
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

(:action moveinthelog-activitye-ev89-ev90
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

(:action moveinthelog-activityj-ev91-ev92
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

(:action moveinthelog-activitye-ev92-ev93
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

(:action moveinthelog-activityc-ev93-ev94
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

(:action moveinthelog-activityh-ev94-ev95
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

(:action moveinthelog-activitye-ev95-ev96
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

(:action moveinthelog-activityn-ev96-ev97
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

(:action moveinthelog-activityu-ev97-ev98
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

(:action moveinthelog-activityt-ev98-ev99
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

(:action moveinthelog-activityh-ev99-ev100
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

(:action moveinthelog-activityc-ev100-ev101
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

(:action moveinthelog-activitya-ev101-ev102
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

(:action moveinthelog-activitya-ev102-ev103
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

(:action moveinthelog-activitye-ev103-ev104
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

(:action moveinthelog-activityd-ev104-ev105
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

(:action moveinthelog-activityc-ev105-ev106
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

(:action moveinthelog-activityk-ev107-ev108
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

(:action moveinthelog-activityb-ev108-ev109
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

(:action moveinthelog-activityd-ev109-ev110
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

(:action moveinthelog-activitya-ev110-ev111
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

(:action moveinthelog-activitya-ev112-ev113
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

(:action moveinthelog-activityc-ev113-ev114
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

(:action moveinthelog-activitye-ev115-ev116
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

(:action moveinthelog-activityi-ev116-ev117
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

(:action moveinthelog-activityh-ev117-ev118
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

(:action moveinthelog-activityo-ev118-ev119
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

(:action moveinthelog-activityo-ev119-ev120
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

(:action moveinthelog-activityi-ev121-ev122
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

(:action moveinthelog-activityb-ev122-ev123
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

(:action moveinthelog-activityn-ev123-ev124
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

(:action moveinthelog-activityf-ev124-ev125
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

(:action moveinthelog-activityf-ev126-ev127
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

(:action moveinthelog-activityk-ev127-ev128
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

(:action moveinthelog-activityh-ev129-ev130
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

(:action moveinthelog-activityo-ev130-ev131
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

(:action moveinthelog-activityf-ev131-ev132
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

(:action moveinthelog-activityb-ev132-ev133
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

(:action moveinthelog-activityd-ev133-ev134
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

(:action moveinthelog-activityf-ev134-ev135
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

(:action moveinthelog-activityg-ev135-ev136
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

(:action moveinthelog-activityd-ev136-ev137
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

(:action moveinthelog-activitye-ev137-ev138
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

(:action moveinthelog-activityf-ev138-ev139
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

(:action moveinthelog-activityb-ev140-ev141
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

(:action moveinthelog-activityc-ev141-ev142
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

(:action moveinthelog-activityn-ev142-ev143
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

(:action moveinthelog-activityd-ev143-ev144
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

(:action moveinthelog-activityb-ev144-ev145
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

(:action moveinthelog-activityt-ev146-ev147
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

(:action moveinthelog-activityk-ev147-ev148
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

(:action moveinthelog-activitym-ev148-ev149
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

(:action moveinthelog-activityn-ev149-ev150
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

(:action moveinthelog-activityo-ev150-ev151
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

(:action moveinthelog-activityd-ev151-ev152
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

(:action moveinthelog-activitys-ev152-ev153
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

(:action moveinthelog-activityr-ev153-ev154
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

(:action moveinthelog-activityd-ev154-ev155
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

(:action moveinthelog-activityh-ev155-ev156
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

(:action moveinthelog-activityi-ev156-ev157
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

(:action moveinthelog-activityn-ev158-ev159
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

(:action moveinthelog-activityj-ev159-ev160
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

(:action moveinthelog-activitys-ev160-ev161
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

(:action moveinthelog-activitym-ev162-ev163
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

(:action moveinthelog-activityi-ev163-ev164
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

(:action moveinthelog-activityb-ev164-ev165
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

(:action moveinthelog-activitya-ev165-ev166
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

(:action moveinthelog-activityo-ev166-ev167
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

(:action moveinthelog-activityn-ev167-ev168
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

(:action moveinthelog-activityh-ev168-ev169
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

(:action moveinthelog-activityr-ev169-ev170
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

(:action moveinthelog-activityf-ev170-ev171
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

(:action moveinthelog-activityd-ev171-ev172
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

(:action moveinthelog-activityd-ev172-ev173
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

(:action moveinthelog-activitya-ev173-ev174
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

(:action moveinthelog-activityf-ev174-ev175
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

(:action moveinthelog-activityi-ev175-ev176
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

(:action moveinthelog-activityg-ev176-ev177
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

(:action moveinthelog-activityb-ev177-ev178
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

(:action moveinthelog-activityp-ev178-ev179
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

(:action moveinthelog-activityn-ev179-ev180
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

(:action moveinthelog-activityk-ev180-ev181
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

(:action moveinthelog-activityq-ev181-ev182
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

(:action moveinthelog-activitya-ev182-ev183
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

(:action moveinthelog-activitye-ev183-ev184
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

(:action moveinthelog-activityb-ev184-ev185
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

(:action moveinthelog-activityi-ev186-ev187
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

(:action moveinthelog-activityc-ev187-ev188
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

(:action moveinthelog-activitye-ev188-ev189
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

(:action moveinthelog-activityn-ev189-ev190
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

(:action moveinthelog-activityq-ev190-ev191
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

(:action moveinthelog-activityl-ev191-ev192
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

(:action moveinthelog-activityt-ev192-ev193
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

(:action moveinthelog-activityl-ev193-ev194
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

(:action moveinthelog-activityd-ev194-ev195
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

(:action moveinthelog-activitye-ev195-ev196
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

(:action moveinthelog-activityf-ev196-ev197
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

(:action moveinthelog-activityj-ev197-ev198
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

(:action moveinthelog-activityl-ev198-ev199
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

(:action moveinthelog-activityc-ev199-ev200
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

(:action moveinthelog-activitys-ev200-ev201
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

(:action moveinthelog-activityq-ev201-ev202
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

(:action moveinthelog-activitye-ev202-ev203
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

(:action moveinthelog-activityn-ev203-ev204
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

(:action moveinthelog-activityu-ev204-ev205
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

(:action moveinthelog-activityj-ev205-ev206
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

(:action moveinthelog-activityi-ev206-ev207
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

(:action moveinthelog-activityl-ev207-ev208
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

(:action moveinthelog-activitye-ev208-ev209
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

(:action moveinthelog-activityg-ev209-ev210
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

(:action moveinthelog-activityt-ev210-ev211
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

(:action moveinthelog-activitys-ev211-ev212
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

(:action moveinthelog-activityd-ev212-ev213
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

(:action moveinthelog-activityf-ev213-ev214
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

(:action moveinthelog-activityg-ev214-ev215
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

(:action moveinthelog-activityt-ev215-ev216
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

(:action moveinthelog-activityo-ev216-ev217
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

(:action moveinthelog-activityf-ev218-ev219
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

(:action moveinthelog-activityp-ev219-ev220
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

(:action moveinthelog-activityj-ev221-ev222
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

(:action moveinthelog-activityp-ev222-ev223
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

(:action moveinthelog-activitya-ev223-ev224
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

(:action moveinthelog-activityi-ev224-ev225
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

(:action moveinthelog-activitym-ev225-ev226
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

(:action moveinthelog-activityu-ev226-ev227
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

(:action moveinthelog-activityb-ev227-ev228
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

(:action moveinthelog-activityp-ev228-ev229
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

(:action moveinthelog-activitym-ev229-ev230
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

(:action moveinthelog-activitya-ev230-ev231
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

(:action moveinthelog-activityc-ev231-ev232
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

(:action moveinthelog-activityl-ev232-ev233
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

(:action moveinthelog-activityf-ev233-ev234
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

(:action moveinthelog-activityu-ev234-ev235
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

(:action moveinthelog-activityc-ev235-ev236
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

(:action moveinthelog-activitya-ev237-ev238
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

(:action moveinthelog-activityu-ev238-ev239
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

(:action moveinthelog-activityf-ev239-ev240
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

(:action moveinthelog-activityk-ev240-ev241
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

(:action moveinthelog-activityb-ev241-ev242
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

(:action moveinthelog-activityj-ev242-ev243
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

(:action moveinthelog-activityc-ev243-ev244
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

(:action moveinthelog-activityp-ev244-ev245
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

(:action moveinthelog-activityk-ev247-ev248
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

(:action moveinthelog-activitym-ev248-ev249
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

(:action moveinthelog-activityc-ev249-ev250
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

(:action moveinthelog-activityn-ev250-ev251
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

(:action moveinthelog-activityh-ev251-ev252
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

(:action moveinthelog-activityd-ev252-ev253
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

(:action moveinthelog-activityh-ev253-ev254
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

(:action moveinthelog-activityj-ev254-ev255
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

(:action moveinthelog-activitym-ev255-ev256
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

(:action moveinthelog-activityc-ev256-ev257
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

(:action moveinthelog-activityp-ev257-ev258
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

(:action moveinthelog-activitye-ev259-ev260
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

(:action moveinthelog-activityn-ev260-ev261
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

(:action moveinthelog-activityo-ev261-ev262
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

(:action moveinthelog-activityo-ev262-ev263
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

(:action moveinthelog-activityp-ev263-ev264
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

(:action moveinthelog-activityc-ev264-ev265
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

(:action moveinthelog-activityc-ev265-evend
    :parameters ()
    :precondition
    (and
        (tracepointer ev265)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev265))
        (tracepointer evend)
        (increase (total-cost) 1)
    )
)

)
