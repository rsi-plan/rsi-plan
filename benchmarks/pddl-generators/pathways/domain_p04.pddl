(define (domain Pathways-Propositional)
(:requirements :typing)

(:types
    level molecule - object
    simple complex - molecule
)

(:constants
    SP1 Skp2 RPA Raf1 pRbp2 pRb-E2F4p1-DP12 pRb Plk1 pCAF p68 p300 p27 p130-E2F5p1-DP12 p130-E2F4p1-DP12 Max m1433 Jun HDAC1-pRbp1-E2F4-DP12 HDAC1-pRbp1-E2F13-DP12 HDAC1-p130-E2F4p1-DP12 HDAC1-p107-E2F4p1-DP12 HDAC1 gP gE2 gcdc25A E2F6-DP12p1 E2F4-DP12p1 E2F13p1-DP12 E2F13-DP12p1 E2F13-DP12 E2F13 cycH C-TAK1 cks1 Chk1 CEBP cdk7 cdk46p3-cycDp1 cdk46p3-cycD cdk2 cdc25C AP2 - simple

    cdc25Cp1 cdk2-cks1 cdk2-cycA-E2F13 cdk2-cycA-E2F13p1 cdk2p2-cks1 cdk2p2-cycA-E2F13 cdk2p2-cycA-E2F13p1 cdk2p2 cdk7-cycH cdk7p1-cycH CEBP-gP CEBP-pRb CEBP-pRb-gP CEBP-pRbp1 CEBP-pRbp1-gP CEBP-pRbp1p2 CEBP-pRbp1p2-gP CEBP-pRbp2 P CEBP-pRbp2-gP c-Myc-AP2 c-Myc-Max-gcdc25A c-Myc-Max E2F13-DP12-gE2 E2F13p1-DP12-gE2 E2F6-DP12p1-gE2 HDAC1-p107-E2F4-DP12p1 HDAC1-p107-E2F4p1-DP12-gE2 HDAC1-p130-E2F4p1-DP12-gE2 HDAC1-pRb-E2F13-DP12-gE2 HDAC1-pRb-E2F13-DP12 HDAC1-pRb-E2F13-DP12p1 HDAC1-pRb-E2F13p1-DP12-gE2 HDAC1-pRb-E2F13p1-DP12 HDAC1-pRb-E2F4p1-DP12 HDAC1-pRbp1-E2F13-DP12-gE2 HDAC1-pRbp1-E2F4-DP12-gE2 m1433-cdc25Cp1p2 cdc25Cp1p2 m1433-cdc25Cp2 cdc25Cp2 p107-E2F4-DP12p1-gE2 p107-E2F4-DP12p1 cdk7p1 p27-cdk2-cycA p27-cdk2-cycEp1 p27-cdk2-cycE p27-cdk2p2-cycA p27-cdk2p2-cycEp1 p27-cdk2p2-cycE p27p1-cdk2-cycA p27p1-cdk2-cycEp1 p27p1-cdk2-cycE p27p1-cdk2p2-cycA p27p1-cdk2p2-cycEp1 p27p1-cdk2p2-cycE p27p1 p68p1 p68p1p2 p68p2 pCAF-p300 cdk2-cycEp1 cdk2-cycE pRb-AP2 pRb-E2F13-DP12-gE2 pRb-E2F13-DP12p1-gE2 pRb-E2F13p1-DP12-gE2 pRb-E2F4-DP12p1 pRb-E2F4p1-DP12-gE2 pRb-Jun pRbp1-AP2 cdk2p2-cycEp1 cdk2p2-cycE pRbp1-E2F13-DP12-gE2 pRbp1-E2F13-DP12p1-gE2 pRbp1-E2F13p1-DP12-gE2 pRbp1-E2F4-DP12p1 pRbp1-Jun pRbp1 pRbp1p2-AP2 pRbp1p2-Jun pRbp2-AP2 pRbp1p2 pRbp2-Jun Raf1-cdc25Ap1 cdc25Ap1 Raf1-cdc25A cdc25A Raf1-p130-E2F4p1-DP12-gE2 Raf1-p130-E2F4p1-DP12 Raf1-p130-E2F5p1-DP12-gE2 Raf1-p130-E2F5p1-DP12 Raf1-pRb-E2F13-DP12-gE2 Raf1-pRb-E2F13-DP12p1-gE2 Raf1-pRb-E2F13-DP12p1 pRb-E2F13-DP12p1 Raf1-pRb-E2F13-DP12 pRb-E2F13-DP12 Raf1-pRb-E2F13p1-DP12-gE2 Raf1-pRb-E2F13p1-DP12 pRb-E2F13p1-DP12 Raf1-pRb-E2F4p1-DP12-gE2 Raf1-pRb-E2F4p1-DP12 Raf1-pRbp1-E2F13-DP12-gE2 Raf1-pRbp1-E2F13-DP12p1-gE2 Raf1-pRbp1-E2F13-DP12p1 pRbp1-E2F13-DP12p1 Raf1-pRbp1-E2F13-DP12 pRbp1-E2F13-DP12 Raf1-pRbp1-E2F13p1-DP12-gE2 Raf1-pRbp1-E2F13p1-DP12 pRbp1-E2F13p1-DP12 RPA-cycA Skp2-cdk2-cycA Skp2-cdk2p2-cycA Skp2p1 cdk2-cycA cdk2p2-cycA SP1-E2F13-gP SP1-E2F13p1-gP SP1-E2F13p1 E2F13p1 SP1-E2F13 c-Myc cycA cycD cycDp1 cycE cycEp1 p19ARF pol SP1-gP SP1-p107-gP SP1-p107p1-gP SP1-p107p1 p107p1 SP1-p107 p107 - complex)

(:predicates
    (association-reaction ?x1 ?x2 - molecule ?x3 - complex)
    (catalyzed-association-reaction ?x1 ?x2 - molecule ?x3 - complex)
    (synthesis-reaction ?x1 ?x2 - molecule)
    (possible ?x - molecule)
    (available ?x - molecule)
    (chosen ?s - simple)
    (next ?l1 ?l2 - level)
    (num-subs ?l - level)
    (goal1)
    (goal2)
    (goal3)
    (goal4)
    (goal5)
    (goal6)
    (goal7)
    (goal8)
    (goal9)
    (goal10)
)

(:action choose
 :parameters (?x - simple ?l1 ?l2 - level)
 :precondition (and (possible ?x) (not (chosen ?x))
                    (num-subs ?l2) (next ?l1 ?l2))
 :effect (and (chosen ?x) (not (num-subs ?l2)) (num-subs ?l1)))

(:action initialize
  :parameters (?x - simple)
  :precondition (and (chosen ?x))
  :effect (and (available ?x)))

(:action associate
 :parameters (?x1 ?x2 - molecule ?x3 - complex)
 :precondition (and (association-reaction ?x1  ?x2  ?x3)
                    (available ?x1) (available ?x2))
 :effect (and  (not (available ?x1)) (not (available ?x2)) (available ?x3)))

(:action associate-with-catalyze
 :parameters (?x1 ?x2 - molecule ?x3 - complex)
 :precondition (and (catalyzed-association-reaction ?x1 ?x2 ?x3)
                    (available ?x1) (available ?x2))
 :effect (and (not (available ?x1)) (available ?x3)))

(:action synthesize
 :parameters (?x1 ?x2 - molecule)
 :precondition (and (synthesis-reaction ?x1 ?x2) (available ?x1))
 :effect (and (available ?x2)))

(:action DUMMY-STRIPS-ACTION-0
 :parameters ()
 :precondition (available SP1-E2F13p1-gP)
 :effect (and (goal1)))

(:action DUMMY-STRIPS-ACTION-1
 :parameters ()
 :precondition (available Raf1-cdc25A)
 :effect (and (goal1)))

(:action DUMMY-STRIPS-ACTION-2
 :parameters ()
 :precondition (available Raf1-cdc25Ap1)
 :effect (and (goal2)))

(:action DUMMY-STRIPS-ACTION-3
 :parameters ()
 :precondition (available cdc25Ap1)
 :effect (and (goal2)))

(:action DUMMY-STRIPS-ACTION-4
 :parameters ()
 :precondition (available cdk2p2-cycA-E2F13p1)
 :effect (and (goal3)))

(:action DUMMY-STRIPS-ACTION-5
 :parameters ()
 :precondition (available SP1-E2F13p1)
 :effect (and (goal3)))

(:action DUMMY-STRIPS-ACTION-6
 :parameters ()
 :precondition (available CEBP-pRbp1p2-gP)
 :effect (and (goal4)))

(:action DUMMY-STRIPS-ACTION-7
 :parameters ()
 :precondition (available cdc25A)
 :effect (and (goal4)))

(:action DUMMY-STRIPS-ACTION-8
 :parameters ()
 :precondition (available p27p1-cdk2p2-cycA)
 :effect (and (goal5)))

(:action DUMMY-STRIPS-ACTION-9
 :parameters ()
 :precondition (available cdk2-cycA-E2F13p1)
 :effect (and (goal5)))

(:action DUMMY-STRIPS-ACTION-10
 :parameters ()
 :precondition (available p27p1-cdk2-cycEp1)
 :effect (and (goal6)))

(:action DUMMY-STRIPS-ACTION-11
 :parameters ()
 :precondition (available p27p1-cdk2p2-cycE)
 :effect (and (goal6)))

(:action DUMMY-STRIPS-ACTION-12
 :parameters ()
 :precondition (available HDAC1-pRb-E2F13p1-DP12-gE2)
 :effect (and (goal7)))

(:action DUMMY-STRIPS-ACTION-13
 :parameters ()
 :precondition (available HDAC1-p107-E2F4-DP12p1)
 :effect (and (goal7)))

(:action DUMMY-STRIPS-ACTION-14
 :parameters ()
 :precondition (available Skp2p1)
 :effect (and (goal8)))

(:action DUMMY-STRIPS-ACTION-15
 :parameters ()
 :precondition (available p27p1-cdk2p2-cycEp1)
 :effect (and (goal8)))

(:action DUMMY-STRIPS-ACTION-16
 :parameters ()
 :precondition (available p27p1-cdk2-cycE)
 :effect (and (goal9)))

(:action DUMMY-STRIPS-ACTION-17
 :parameters ()
 :precondition (available p27-cdk2p2-cycA)
 :effect (and (goal9)))

(:action DUMMY-STRIPS-ACTION-18
 :parameters ()
 :precondition (available HDAC1-pRb-E2F13-DP12)
 :effect (and (goal10)))

(:action DUMMY-STRIPS-ACTION-19
 :parameters ()
 :precondition (available p27p1-cdk2-cycA)
 :effect (and (goal10)))

)
