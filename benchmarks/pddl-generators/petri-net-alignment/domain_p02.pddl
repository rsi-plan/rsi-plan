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
(:action movesync-activityo-ev3
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev3)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev3))
        (tracepointer ev4)
    )
)

(:action movesync-activityo-ev6
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev6)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev6))
        (tracepointer ev7)
    )
)

(:action movesync-activityo-ev14
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev14)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev14))
        (tracepointer ev15)
    )
)

(:action movesync-activityo-ev59
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev59)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev59))
        (tracepointer ev60)
    )
)

(:action movesync-activityo-ev77
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev77)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev77))
        (tracepointer ev78)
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

(:action movesync-activityu-ev29
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev29)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev29))
        (tracepointer ev30)
    )
)

(:action movesync-activityu-ev70
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev70)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev70))
        (tracepointer ev71)
    )
)

(:action movesync-activityu-ev107
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev107)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev107))
        (tracepointer ev108)
    )
)

(:action movesync-activityu-ev109
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev109)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev109))
        (tracepointer ev110)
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

(:action movesync-activityu-ev127
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev127)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev127))
        (tracepointer ev128)
    )
)

(:action movesync-activityu-ev140
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev140)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev140))
        (tracepointer ev141)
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

(:action movesync-activityb-ev15
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev15)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev15))
        (tracepointer ev16)
    )
)

(:action movesync-activityb-ev20
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev20)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev20))
        (tracepointer ev21)
    )
)

(:action movesync-activityb-ev47
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev47)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev47))
        (tracepointer ev48)
    )
)

(:action movesync-activityb-ev73
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev73)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev73))
        (tracepointer ev74)
    )
)

(:action movesync-activityb-ev74
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev74)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev74))
        (tracepointer ev75)
    )
)

(:action movesync-activityb-ev106
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev106)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev106))
        (tracepointer ev107)
    )
)

(:action movesync-activityb-ev145
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev145)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev145))
        (tracepointer ev146)
    )
)

(:action movesync-activityb-ev147
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev147)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev147))
        (tracepointer ev148)
    )
)

(:action movesync-activityb-ev148
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev148)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev148))
        (tracepointer ev149)
    )
)

(:action movesync-activityb-ev157
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev157)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev157))
        (tracepointer ev158)
    )
)

(:action movesync-activityb-ev158
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev158)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev158))
        (tracepointer ev159)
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

(:action movesync-activitys-ev92
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev92)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev92))
        (tracepointer ev93)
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

(:action movesync-activityt-ev12
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev12)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev12))
        (tracepointer ev13)
    )
)

(:action movesync-activityt-ev33
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev33)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev33))
        (tracepointer ev34)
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

(:action movesync-activityt-ev49
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev49)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev49))
        (tracepointer ev50)
    )
)

(:action movesync-activityt-ev60
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev60)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev60))
        (tracepointer ev61)
    )
)

(:action movesync-activityt-ev97
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev97)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev97))
        (tracepointer ev98)
    )
)

(:action movesync-activityt-ev141
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev141)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev141))
        (tracepointer ev142)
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

(:action movesync-activityf-ev10
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev10)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev10))
        (tracepointer ev11)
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

(:action movesync-activityf-ev38
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev38)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev38))
        (tracepointer ev39)
    )
)

(:action movesync-activityf-ev46
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev46)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev46))
        (tracepointer ev47)
    )
)

(:action movesync-activityf-ev83
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev83)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev83))
        (tracepointer ev84)
    )
)

(:action movesync-activityf-ev86
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev86)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev86))
        (tracepointer ev87)
    )
)

(:action movesync-activityf-ev100
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev100)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev100))
        (tracepointer ev101)
    )
)

(:action movesync-activityf-ev118
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev118)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev118))
        (tracepointer ev119)
    )
)

(:action movesync-activityf-ev121
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev121)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev121))
        (tracepointer ev122)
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

(:action movesync-activityf-ev130
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev130)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev130))
        (tracepointer ev131)
    )
)

(:action movesync-activityf-ev135
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev135)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev135))
        (tracepointer ev136)
    )
)

(:action movesync-activityf-ev143
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev143)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev143))
        (tracepointer ev144)
    )
)

(:action movesync-activityf-ev149
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev149)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev149))
        (tracepointer ev150)
    )
)

(:action movesync-activityf-ev152
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev152)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev152))
        (tracepointer ev153)
    )
)

(:action movesync-activityf-ev156
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev156)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev156))
        (tracepointer ev157)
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

(:action movesync-activityh-ev79
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev79)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev79))
        (tracepointer ev80)
    )
)

(:action movesync-activityh-ev85
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev85)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev85))
        (tracepointer ev86)
    )
)

(:action movesync-activityh-ev104
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev104)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev104))
        (tracepointer ev105)
    )
)

(:action movesync-activityh-ev111
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev111)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev111))
        (tracepointer ev112)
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

(:action movesync-activityi-ev4
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev4)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev4))
        (tracepointer ev5)
    )
)

(:action movesync-activityi-ev18
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev18)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev18))
        (tracepointer ev19)
    )
)

(:action movesync-activityi-ev69
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev69)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev69))
        (tracepointer ev70)
    )
)

(:action movesync-activityi-ev142
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev142)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev142))
        (tracepointer ev143)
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

(:action movesync-activitym-ev21
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev21)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev21))
        (tracepointer ev22)
    )
)

(:action movesync-activitym-ev27
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev27)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev27))
        (tracepointer ev28)
    )
)

(:action movesync-activitym-ev51
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev51)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev51))
        (tracepointer ev52)
    )
)

(:action movesync-activitym-ev52
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev52)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev52))
        (tracepointer ev53)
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

(:action movesync-activitym-ev123
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev123)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev123))
        (tracepointer ev124)
    )
)

(:action movesync-activitym-ev163
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev163)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev163))
        (tracepointer ev164)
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

(:action movesync-activityg-ev11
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
        (token t963)
        (not (tracepointer ev11))
        (tracepointer ev12)
    )
)

(:action movesync-activityg-ev71
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev71)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev71))
        (tracepointer ev72)
    )
)

(:action movesync-activityg-ev93
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev93)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev93))
        (tracepointer ev94)
    )
)

(:action movesync-activityg-ev105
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
        (token t963)
        (not (tracepointer ev105))
        (tracepointer ev106)
    )
)

(:action movesync-activityg-ev128
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev128)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev128))
        (tracepointer ev129)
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

(:action movesync-activityq-ev16
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev16)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev16))
        (tracepointer ev17)
    )
)

(:action movesync-activityq-ev17
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev17)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev17))
        (tracepointer ev18)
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

(:action movesync-activitya-ev76
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev76)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev76))
        (tracepointer ev77)
    )
)

(:action movesync-activitya-ev90
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev90)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev90))
        (tracepointer ev91)
    )
)

(:action movesync-activitya-ev95
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev95)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev95))
        (tracepointer ev96)
    )
)

(:action movesync-activitya-ev99
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev99)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev99))
        (tracepointer ev100)
    )
)

(:action movesync-activitya-ev108
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev108)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev108))
        (tracepointer ev109)
    )
)

(:action movesync-activitya-ev138
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev138)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev138))
        (tracepointer ev139)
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

(:action movesync-activityp-ev19
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev19)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev19))
        (tracepointer ev20)
    )
)

(:action movesync-activityp-ev48
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev48)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev48))
        (tracepointer ev49)
    )
)

(:action movesync-activityp-ev87
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev87)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev87))
        (tracepointer ev88)
    )
)

(:action movesync-activityp-ev112
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev112)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev112))
        (tracepointer ev113)
    )
)

(:action movesync-activityp-ev132
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev132)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev132))
        (tracepointer ev133)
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

(:action movesync-activityc-ev26
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev26)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev26))
        (tracepointer ev27)
    )
)

(:action movesync-activityc-ev28
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev28)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev28))
        (tracepointer ev29)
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

(:action movesync-activityc-ev50
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev50)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev50))
        (tracepointer ev51)
    )
)

(:action movesync-activityc-ev53
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev53)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev53))
        (tracepointer ev54)
    )
)

(:action movesync-activityc-ev62
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev62)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev62))
        (tracepointer ev63)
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

(:action movesync-activityc-ev80
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev80)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev80))
        (tracepointer ev81)
    )
)

(:action movesync-activityc-ev89
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev89)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev89))
        (tracepointer ev90)
    )
)

(:action movesync-activityc-ev114
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev114)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev114))
        (tracepointer ev115)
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

(:action movesync-activityc-ev134
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev134)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev134))
        (tracepointer ev135)
    )
)

(:action movesync-activityc-ev144
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev144)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev144))
        (tracepointer ev145)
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

(:action movesync-activityc-ev155
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev155)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev155))
        (tracepointer ev156)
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

(:action movesync-activityn-ev31
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev31)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev31))
        (tracepointer ev32)
    )
)

(:action movesync-activityn-ev39
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev39)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev39))
        (tracepointer ev40)
    )
)

(:action movesync-activityn-ev72
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev72)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev72))
        (tracepointer ev73)
    )
)

(:action movesync-activityn-ev78
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev78)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev78))
        (tracepointer ev79)
    )
)

(:action movesync-activityn-ev102
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev102)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev102))
        (tracepointer ev103)
    )
)

(:action movesync-activityn-ev146
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev146)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev146))
        (tracepointer ev147)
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

(:action movesync-activityl-ev23
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev23)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev23))
        (tracepointer ev24)
    )
)

(:action movesync-activityl-ev55
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev55)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev55))
        (tracepointer ev56)
    )
)

(:action movesync-activityl-ev68
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev68)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev68))
        (tracepointer ev69)
    )
)

(:action movesync-activityl-ev84
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev84)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev84))
        (tracepointer ev85)
    )
)

(:action movesync-activityl-ev98
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev98)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev98))
        (tracepointer ev99)
    )
)

(:action movesync-activityl-ev159
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev159)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev159))
        (tracepointer ev160)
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

(:action movesync-activityd-ev9
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev9)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev9))
        (tracepointer ev10)
    )
)

(:action movesync-activityd-ev25
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev25)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev25))
        (tracepointer ev26)
    )
)

(:action movesync-activityd-ev30
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev30)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev30))
        (tracepointer ev31)
    )
)

(:action movesync-activityd-ev35
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev35)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev35))
        (tracepointer ev36)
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

(:action movesync-activityd-ev37
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev37)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev37))
        (tracepointer ev38)
    )
)

(:action movesync-activityd-ev42
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev42)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev42))
        (tracepointer ev43)
    )
)

(:action movesync-activityd-ev67
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev67)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev67))
        (tracepointer ev68)
    )
)

(:action movesync-activityd-ev91
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev91)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev91))
        (tracepointer ev92)
    )
)

(:action movesync-activityd-ev96
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev96)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev96))
        (tracepointer ev97)
    )
)

(:action movesync-activityd-ev116
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev116)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev116))
        (tracepointer ev117)
    )
)

(:action movesync-activityd-ev119
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev119)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev119))
        (tracepointer ev120)
    )
)

(:action movesync-activityd-ev137
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev137)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev137))
        (tracepointer ev138)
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

(:action movesync-activityd-ev164
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev164)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev164))
        (tracepointer evend)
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

(:action movesync-activityr-ev45
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev45)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev45))
        (tracepointer ev46)
    )
)

(:action movesync-activityr-ev57
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev57)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev57))
        (tracepointer ev58)
    )
)

(:action movesync-activityr-ev88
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

(:action movesync-activityk-ev22
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev22)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev22))
        (tracepointer ev23)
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

(:action movesync-activityk-ev61
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev61)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev61))
        (tracepointer ev62)
    )
)

(:action movesync-activityk-ev110
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev110)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev110))
        (tracepointer ev111)
    )
)

(:action movesync-activityk-ev126
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev126)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev126))
        (tracepointer ev127)
    )
)

(:action movesync-activityk-ev133
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev133)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev133))
        (tracepointer ev134)
    )
)

(:action movesync-activityk-ev136
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev136)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev136))
        (tracepointer ev137)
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

(:action movesync-activityj-ev32
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev32)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev32))
        (tracepointer ev33)
    )
)

(:action movesync-activityj-ev54
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev54)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev54))
        (tracepointer ev55)
    )
)

(:action movesync-activityj-ev64
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev64)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev64))
        (tracepointer ev65)
    )
)

(:action movesync-activityj-ev94
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev94)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev94))
        (tracepointer ev95)
    )
)

(:action movesync-activityj-ev162
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev162)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev162))
        (tracepointer ev163)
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

(:action movesync-activitye-ev8
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev8)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev8))
        (tracepointer ev9)
    )
)

(:action movesync-activitye-ev41
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev41)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev41))
        (tracepointer ev42)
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

(:action movesync-activitye-ev58
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev58)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev58))
        (tracepointer ev59)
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

(:action movesync-activitye-ev66
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev66)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev66))
        (tracepointer ev67)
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

(:action movesync-activitye-ev81
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev81)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev81))
        (tracepointer ev82)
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

(:action movesync-activitye-ev101
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev101)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev101))
        (tracepointer ev102)
    )
)

(:action movesync-activitye-ev113
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev113)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev113))
        (tracepointer ev114)
    )
)

(:action movesync-activitye-ev117
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev117)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev117))
        (tracepointer ev118)
    )
)

(:action movesync-activitye-ev125
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev125)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev125))
        (tracepointer ev126)
    )
)

(:action movesync-activitye-ev129
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev129)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev129))
        (tracepointer ev130)
    )
)

(:action movesync-activitye-ev131
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev131)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev131))
        (tracepointer ev132)
    )
)

(:action movesync-activitye-ev154
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev154)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev154))
        (tracepointer ev155)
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

(:action moveinthelog-activityo-ev3-ev4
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

(:action moveinthelog-activityi-ev4-ev5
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

(:action moveinthelog-activityo-ev6-ev7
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

(:action moveinthelog-activitye-ev8-ev9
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

(:action moveinthelog-activityd-ev9-ev10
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

(:action moveinthelog-activityf-ev10-ev11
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

(:action moveinthelog-activityg-ev11-ev12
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

(:action moveinthelog-activityt-ev12-ev13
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

(:action moveinthelog-activityo-ev14-ev15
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

(:action moveinthelog-activityb-ev15-ev16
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

(:action moveinthelog-activityq-ev16-ev17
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

(:action moveinthelog-activityq-ev17-ev18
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

(:action moveinthelog-activityi-ev18-ev19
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

(:action moveinthelog-activityp-ev19-ev20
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

(:action moveinthelog-activityb-ev20-ev21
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

(:action moveinthelog-activitym-ev21-ev22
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

(:action moveinthelog-activityk-ev22-ev23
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

(:action moveinthelog-activityl-ev23-ev24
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

(:action moveinthelog-activityd-ev25-ev26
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

(:action moveinthelog-activityc-ev26-ev27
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

(:action moveinthelog-activitym-ev27-ev28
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

(:action moveinthelog-activityc-ev28-ev29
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

(:action moveinthelog-activityu-ev29-ev30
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

(:action moveinthelog-activityd-ev30-ev31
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

(:action moveinthelog-activityn-ev31-ev32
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

(:action moveinthelog-activityj-ev32-ev33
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

(:action moveinthelog-activityt-ev33-ev34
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

(:action moveinthelog-activityd-ev35-ev36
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

(:action moveinthelog-activityd-ev37-ev38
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

(:action moveinthelog-activityf-ev38-ev39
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

(:action moveinthelog-activityn-ev39-ev40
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

(:action moveinthelog-activitye-ev41-ev42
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

(:action moveinthelog-activityd-ev42-ev43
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

(:action moveinthelog-activityr-ev45-ev46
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

(:action moveinthelog-activityf-ev46-ev47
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

(:action moveinthelog-activityb-ev47-ev48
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

(:action moveinthelog-activityp-ev48-ev49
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

(:action moveinthelog-activityt-ev49-ev50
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

(:action moveinthelog-activityc-ev50-ev51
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

(:action moveinthelog-activitym-ev51-ev52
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

(:action moveinthelog-activitym-ev52-ev53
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

(:action moveinthelog-activityc-ev53-ev54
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

(:action moveinthelog-activityj-ev54-ev55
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

(:action moveinthelog-activityl-ev55-ev56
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

(:action moveinthelog-activityr-ev57-ev58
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

(:action moveinthelog-activitye-ev58-ev59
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

(:action moveinthelog-activityo-ev59-ev60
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

(:action moveinthelog-activityt-ev60-ev61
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

(:action moveinthelog-activityk-ev61-ev62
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

(:action moveinthelog-activityc-ev62-ev63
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

(:action moveinthelog-activityj-ev64-ev65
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

(:action moveinthelog-activitye-ev66-ev67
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

(:action moveinthelog-activityd-ev67-ev68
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

(:action moveinthelog-activityl-ev68-ev69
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

(:action moveinthelog-activityi-ev69-ev70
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

(:action moveinthelog-activityu-ev70-ev71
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

(:action moveinthelog-activityg-ev71-ev72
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

(:action moveinthelog-activityn-ev72-ev73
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

(:action moveinthelog-activityb-ev73-ev74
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

(:action moveinthelog-activityb-ev74-ev75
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

(:action moveinthelog-activitya-ev76-ev77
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

(:action moveinthelog-activityo-ev77-ev78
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

(:action moveinthelog-activityn-ev78-ev79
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

(:action moveinthelog-activityh-ev79-ev80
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

(:action moveinthelog-activityc-ev80-ev81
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

(:action moveinthelog-activitye-ev81-ev82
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

(:action moveinthelog-activityf-ev83-ev84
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

(:action moveinthelog-activityl-ev84-ev85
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

(:action moveinthelog-activityh-ev85-ev86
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

(:action moveinthelog-activityf-ev86-ev87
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

(:action moveinthelog-activityp-ev87-ev88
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

(:action moveinthelog-activityr-ev88-ev89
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

(:action moveinthelog-activityc-ev89-ev90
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

(:action moveinthelog-activitya-ev90-ev91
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

(:action moveinthelog-activityd-ev91-ev92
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

(:action moveinthelog-activitys-ev92-ev93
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

(:action moveinthelog-activityg-ev93-ev94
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

(:action moveinthelog-activityj-ev94-ev95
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

(:action moveinthelog-activitya-ev95-ev96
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

(:action moveinthelog-activityd-ev96-ev97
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

(:action moveinthelog-activityt-ev97-ev98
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

(:action moveinthelog-activityl-ev98-ev99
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

(:action moveinthelog-activitya-ev99-ev100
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

(:action moveinthelog-activityf-ev100-ev101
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

(:action moveinthelog-activitye-ev101-ev102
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

(:action moveinthelog-activityn-ev102-ev103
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

(:action moveinthelog-activityh-ev104-ev105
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

(:action moveinthelog-activityg-ev105-ev106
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

(:action moveinthelog-activityb-ev106-ev107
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

(:action moveinthelog-activityu-ev107-ev108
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

(:action moveinthelog-activitya-ev108-ev109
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

(:action moveinthelog-activityu-ev109-ev110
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

(:action moveinthelog-activityk-ev110-ev111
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

(:action moveinthelog-activityh-ev111-ev112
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

(:action moveinthelog-activityp-ev112-ev113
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

(:action moveinthelog-activitye-ev113-ev114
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

(:action moveinthelog-activityc-ev114-ev115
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

(:action moveinthelog-activityd-ev116-ev117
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

(:action moveinthelog-activitye-ev117-ev118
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

(:action moveinthelog-activityf-ev118-ev119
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

(:action moveinthelog-activityd-ev119-ev120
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

(:action moveinthelog-activityf-ev121-ev122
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

(:action moveinthelog-activitym-ev123-ev124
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

(:action moveinthelog-activitye-ev125-ev126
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

(:action moveinthelog-activityk-ev126-ev127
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

(:action moveinthelog-activityu-ev127-ev128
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

(:action moveinthelog-activityg-ev128-ev129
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

(:action moveinthelog-activitye-ev129-ev130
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

(:action moveinthelog-activityf-ev130-ev131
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

(:action moveinthelog-activitye-ev131-ev132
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

(:action moveinthelog-activityp-ev132-ev133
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

(:action moveinthelog-activityk-ev133-ev134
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

(:action moveinthelog-activityc-ev134-ev135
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

(:action moveinthelog-activityf-ev135-ev136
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

(:action moveinthelog-activityk-ev136-ev137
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

(:action moveinthelog-activityd-ev137-ev138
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

(:action moveinthelog-activitya-ev138-ev139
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

(:action moveinthelog-activityu-ev140-ev141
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

(:action moveinthelog-activityt-ev141-ev142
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

(:action moveinthelog-activityi-ev142-ev143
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

(:action moveinthelog-activityf-ev143-ev144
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

(:action moveinthelog-activityc-ev144-ev145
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

(:action moveinthelog-activityb-ev145-ev146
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

(:action moveinthelog-activityn-ev146-ev147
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

(:action moveinthelog-activityb-ev147-ev148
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

(:action moveinthelog-activityb-ev148-ev149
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

(:action moveinthelog-activityf-ev149-ev150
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

(:action moveinthelog-activityf-ev152-ev153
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

(:action moveinthelog-activitye-ev154-ev155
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

(:action moveinthelog-activityc-ev155-ev156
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

(:action moveinthelog-activityf-ev156-ev157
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

(:action moveinthelog-activityb-ev157-ev158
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

(:action moveinthelog-activityb-ev158-ev159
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

(:action moveinthelog-activityl-ev159-ev160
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

(:action moveinthelog-activityj-ev162-ev163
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

(:action moveinthelog-activitym-ev163-ev164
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

(:action moveinthelog-activityd-ev164-evend
    :parameters ()
    :precondition
    (and
        (tracepointer ev164)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev164))
        (tracepointer evend)
        (increase (total-cost) 1)
    )
)

)
