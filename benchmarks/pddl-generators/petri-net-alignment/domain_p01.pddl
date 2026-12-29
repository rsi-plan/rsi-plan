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
(:action movesync-activityo-ev15
    :parameters ()
    :precondition
    (and
        (token t958)
        (tracepointer ev15)
    )
    :effect
    (and
        (allowed)
        (not (token t958))
        (token t952)
        (not (tracepointer ev15))
        (tracepointer ev16)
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

(:action movesync-activityu-ev38
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev38)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev38))
        (tracepointer ev39)
    )
)

(:action movesync-activityu-ev53
    :parameters ()
    :precondition
    (and
        (token t960)
        (tracepointer ev53)
    )
    :effect
    (and
        (allowed)
        (not (token t960))
        (token t962)
        (not (tracepointer ev53))
        (tracepointer ev54)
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

(:action movesync-activityb-ev61
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev61)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t924)
        (not (tracepointer ev61))
        (tracepointer ev62)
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

(:action movesync-activitys-ev34
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev34)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev34))
        (tracepointer ev35)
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

(:action movesync-activityt-ev13
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev13)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev13))
        (tracepointer ev14)
    )
)

(:action movesync-activityt-ev28
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev28)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev28))
        (tracepointer ev29)
    )
)

(:action movesync-activityt-ev50
    :parameters ()
    :precondition
    (and
        (token t961)
        (tracepointer ev50)
    )
    :effect
    (and
        (allowed)
        (not (token t961))
        (token t960)
        (not (tracepointer ev50))
        (tracepointer ev51)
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

(:action movesync-activityf-ev1
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev1)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev1))
        (tracepointer ev2)
    )
)

(:action movesync-activityf-ev11
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev11)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev11))
        (tracepointer ev12)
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

(:action movesync-activityf-ev43
    :parameters ()
    :precondition
    (and
        (token t966)
        (tracepointer ev43)
    )
    :effect
    (and
        (allowed)
        (not (token t966))
        (token t951)
        (not (tracepointer ev43))
        (tracepointer ev44)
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
        (tracepointer evend)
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

(:action movesync-activityh-ev41
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev41)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev41))
        (tracepointer ev42)
    )
)

(:action movesync-activityh-ev57
    :parameters ()
    :precondition
    (and
        (token t964)
        (tracepointer ev57)
    )
    :effect
    (and
        (allowed)
        (not (token t964))
        (token t949)
        (not (tracepointer ev57))
        (tracepointer ev58)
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

(:action movesync-activityi-ev19
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev19)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev19))
        (tracepointer ev20)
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

(:action movesync-activityi-ev47
    :parameters ()
    :precondition
    (and
        (token t974)
        (tracepointer ev47)
    )
    :effect
    (and
        (allowed)
        (not (token t974))
        (token t972)
        (not (tracepointer ev47))
        (tracepointer ev48)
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

(:action movesync-activitym-ev46
    :parameters ()
    :precondition
    (and
        (token t956)
        (tracepointer ev46)
    )
    :effect
    (and
        (allowed)
        (not (token t956))
        (token t955)
        (not (tracepointer ev46))
        (tracepointer ev47)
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

(:action movesync-activityg-ev10
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev10)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev10))
        (tracepointer ev11)
    )
)

(:action movesync-activityg-ev29
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev29)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev29))
        (tracepointer ev30)
    )
)

(:action movesync-activityg-ev44
    :parameters ()
    :precondition
    (and
        (token t951)
        (tracepointer ev44)
    )
    :effect
    (and
        (allowed)
        (not (token t951))
        (token t963)
        (not (tracepointer ev44))
        (tracepointer ev45)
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

(:action movesync-activityq-ev14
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

(:action movesync-activityq-ev49
    :parameters ()
    :precondition
    (and
        (token t952)
        (tracepointer ev49)
    )
    :effect
    (and
        (allowed)
        (not (token t952))
        (token t953)
        (not (tracepointer ev49))
        (tracepointer ev50)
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

(:action movesync-activitya-ev5
    :parameters ()
    :precondition
    (and
        (token t923)
        (tracepointer ev5)
    )
    :effect
    (and
        (allowed)
        (not (token t923))
        (token t949)
        (not (tracepointer ev5))
        (tracepointer ev6)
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

(:action movesync-activityp-ev16
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev16)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev16))
        (tracepointer ev17)
    )
)

(:action movesync-activityp-ev35
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev35)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev35))
        (tracepointer ev36)
    )
)

(:action movesync-activityp-ev51
    :parameters ()
    :precondition
    (and
        (token t953)
        (tracepointer ev51)
    )
    :effect
    (and
        (allowed)
        (not (token t953))
        (token t959)
        (not (tracepointer ev51))
        (tracepointer ev52)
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

(:action movesync-activityc-ev2
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev2)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev2))
        (tracepointer ev3)
    )
)

(:action movesync-activityc-ev7
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev7)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev7))
        (tracepointer ev8)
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

(:action movesync-activityc-ev58
    :parameters ()
    :precondition
    (and
        (token t949)
        (tracepointer ev58)
    )
    :effect
    (and
        (allowed)
        (not (token t949))
        (token t965)
        (not (tracepointer ev58))
        (tracepointer ev59)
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

(:action movesync-activityn-ev18
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev18)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev18))
        (tracepointer ev19)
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

(:action movesync-activityn-ev48
    :parameters ()
    :precondition
    (and
        (token t955)
        (tracepointer ev48)
    )
    :effect
    (and
        (allowed)
        (not (token t955))
        (token t957)
        (not (tracepointer ev48))
        (tracepointer ev49)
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

(:action movesync-activityl-ev22
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev22)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev22))
        (tracepointer ev23)
    )
)

(:action movesync-activityl-ev36
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev36)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev36))
        (tracepointer ev37)
    )
)

(:action movesync-activityl-ev54
    :parameters ()
    :precondition
    (and
        (token t970)
        (tracepointer ev54)
    )
    :effect
    (and
        (allowed)
        (not (token t970))
        (token t971)
        (not (tracepointer ev54))
        (tracepointer ev55)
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

(:action movesync-activityd-ev6
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev6)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev6))
        (tracepointer ev7)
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

(:action movesync-activityd-ev60
    :parameters ()
    :precondition
    (and
        (token t965)
        (tracepointer ev60)
    )
    :effect
    (and
        (allowed)
        (not (token t965))
        (token t967)
        (not (tracepointer ev60))
        (tracepointer ev61)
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

(:action movesync-activityk-ev20
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev20)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev20))
        (tracepointer ev21)
    )
)

(:action movesync-activityk-ev39
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev39)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev39))
        (tracepointer ev40)
    )
)

(:action movesync-activityk-ev55
    :parameters ()
    :precondition
    (and
        (token t968)
        (tracepointer ev55)
    )
    :effect
    (and
        (allowed)
        (not (token t968))
        (token t969)
        (not (tracepointer ev55))
        (tracepointer ev56)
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

(:action movesync-activityj-ev37
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev37)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev37))
        (tracepointer ev38)
    )
)

(:action movesync-activityj-ev56
    :parameters ()
    :precondition
    (and
        (token t973)
        (tracepointer ev56)
    )
    :effect
    (and
        (allowed)
        (not (token t973))
        (token t954)
        (not (tracepointer ev56))
        (tracepointer ev57)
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

(:action movesync-activitye-ev4
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev4)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev4))
        (tracepointer ev5)
    )
)

(:action movesync-activitye-ev9
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev9)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev9))
        (tracepointer ev10)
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

(:action movesync-activitye-ev45
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev45)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev45))
        (tracepointer ev46)
    )
)

(:action movesync-activitye-ev59
    :parameters ()
    :precondition
    (and
        (token t967)
        (tracepointer ev59)
    )
    :effect
    (and
        (allowed)
        (not (token t967))
        (token t966)
        (not (tracepointer ev59))
        (tracepointer ev60)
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

(:action moveinthelog-activityf-ev1-ev2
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

(:action moveinthelog-activityc-ev2-ev3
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

(:action moveinthelog-activitye-ev4-ev5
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

(:action moveinthelog-activitya-ev5-ev6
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

(:action moveinthelog-activityd-ev6-ev7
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

(:action moveinthelog-activityc-ev7-ev8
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

(:action moveinthelog-activitye-ev9-ev10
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

(:action moveinthelog-activityg-ev10-ev11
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

(:action moveinthelog-activityf-ev11-ev12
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

(:action moveinthelog-activityt-ev13-ev14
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

(:action moveinthelog-activityq-ev14-ev15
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

(:action moveinthelog-activityo-ev15-ev16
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

(:action moveinthelog-activityp-ev16-ev17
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

(:action moveinthelog-activityn-ev18-ev19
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

(:action moveinthelog-activityi-ev19-ev20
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

(:action moveinthelog-activityk-ev20-ev21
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

(:action moveinthelog-activityl-ev22-ev23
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

(:action moveinthelog-activityt-ev28-ev29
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

(:action moveinthelog-activityg-ev29-ev30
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

(:action moveinthelog-activitys-ev34-ev35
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

(:action moveinthelog-activityp-ev35-ev36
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

(:action moveinthelog-activityl-ev36-ev37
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

(:action moveinthelog-activityj-ev37-ev38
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

(:action moveinthelog-activityu-ev38-ev39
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

(:action moveinthelog-activityk-ev39-ev40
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

(:action moveinthelog-activityh-ev41-ev42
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

(:action moveinthelog-activityf-ev43-ev44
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

(:action moveinthelog-activityg-ev44-ev45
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

(:action moveinthelog-activitye-ev45-ev46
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

(:action moveinthelog-activitym-ev46-ev47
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

(:action moveinthelog-activityi-ev47-ev48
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

(:action moveinthelog-activityn-ev48-ev49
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

(:action moveinthelog-activityq-ev49-ev50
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

(:action moveinthelog-activityt-ev50-ev51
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

(:action moveinthelog-activityp-ev51-ev52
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

(:action moveinthelog-activityu-ev53-ev54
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

(:action moveinthelog-activityl-ev54-ev55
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

(:action moveinthelog-activityk-ev55-ev56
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

(:action moveinthelog-activityj-ev56-ev57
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

(:action moveinthelog-activityh-ev57-ev58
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

(:action moveinthelog-activityc-ev58-ev59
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

(:action moveinthelog-activitye-ev59-ev60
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

(:action moveinthelog-activityd-ev60-ev61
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

(:action moveinthelog-activityb-ev61-ev62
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

(:action moveinthelog-activityf-ev62-evend
    :parameters ()
    :precondition
    (and
        (tracepointer ev62)
        (allowed)
    )
    :effect
    (and
        (not (tracepointer ev62))
        (tracepointer evend)
        (increase (total-cost) 1)
    )
)

)
