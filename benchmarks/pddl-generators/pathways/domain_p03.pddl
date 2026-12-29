(define (domain Pathways-Propositional)
(:requirements :typing)

(:types
    level molecule - object
    simple complex - molecule
)

(:constants
    Wee1 SP1 Skp2 Skp1 RPA Raf1 pRbp2 pRb-E2F4p1-DP12 p53p1 p53 p130-E2F5p1-DP12 Max Jun HDAC1-pRbp1-E2F13-DP12 HDAC1-p130-E2F4p1-DP12 HDAC1-p107-E2F4p1-DP12 HDAC1 gP gERCC1 gE2 gcdc25A E2F5 E2F4-DP12p1 E2F4 E2F3 E2F13p1-DP12 E2F13-DP12p1 E2F13-DP12 E2F1 DP12 cks1 Chk1 CEBP cdk46p3-cycDp1 cdk2p2-cycB cdk2-cycB cdk2 cdk1p1p2 cdc25C - simple

    cdk1p1p2-cks1 cdk1p1p2-Gadd45 cdk2-cks1 cdk2p1-cycB cdk2p1p2-cycB CEBP-gP CEBP-pRbp1p2 CEBP-pRbp1p2-gP CEBP-pRbp2 P CEBP-pRbp2-gP c-Myc-Max-gcdc25A c-Myc-Max E2F13-DP12-gE2 E2F13p1-DP12-gE2 E2F1-DP12 E2F3-DP12 E2F4-DP12-gE2 E2F5-DP12-gE2 HDAC1-p107-E2F4-DP12-gE2 HDAC1-p107-E2F4-DP12 HDAC1-p107-E2F4-DP12p1 HDAC1-p107-E2F4p1-DP12-gE2 HDAC1-p130-E2F4p1-DP12-gE2 HDAC1-pRb-E2F4p1-DP12 HDAC1-pRbp1-E2F13-DP12-gE2 Jun-c-Fos-gERCC1 Jun-c-Fos cdc25Cp2 Mdm2-E2F13-DP12 Mdm2-E2F13-DP12p1 Mdm2-E2F13p1-DP12 Mdm2-pRbp1p2 Mdm2-pRbp2 p107-E2F4-DP12-gE2 p107-E2F4-DP12 p107-E2F4-DP12p1-gE2 p107-E2F4-DP12p1 E2F5-DP12 p21-cdk2-cycA p21-cdk2-cycEp1 p21-cdk2-cycE p21-cdk2p1-cycA p21-Gadd45 p53-DP12 p53p1-DP12 Mdm2 Gadd45 cdk2-cycEp1 cdk2-cycE p21 pRb-E2F4p1-DP12-gE2 E2F4-DP12 pRbp1p2-Jun-c-Fos-gERCC1 pRbp1p2-Jun-c-Fos pRbp1p2-Jun pRbp1p2 ERCC1 pRbp2-Jun-c-Fos-gERCC1 pRbp2-Jun-c-Fos c-Fos pRbp2-Jun Raf1-cdc25Ap1 cdc25Ap1 Raf1-cdc25A cdc25A Raf1-p130-E2F5p1-DP12-gE2 Raf1-p130-E2F5p1-DP12 Raf1-pRb-E2F4p1-DP12-gE2 Raf1-pRb-E2F4p1-DP12 RPA-cycA Skp2-cdk2-cycA Skp2-cdk2p1-cycA Skp2-Skp1-cdk2-cycA Skp2-Skp1-cdk2p1-cycA cdk2-cycA cdk2p1-cycA Skp2-Skp1 c-Myc cycA cycD cycDp1 cycE cycEp1 p19ARF pol SP1-gP SP1-p107-gP SP1-p107p1-gP SP1-p107p1 p107p1 SP1-p107 p107 - complex)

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
 :precondition (available Raf1-cdc25A)
 :effect (and (goal1)))

(:action DUMMY-STRIPS-ACTION-1
 :parameters ()
 :precondition (available cdc25Ap1)
 :effect (and (goal1)))

(:action DUMMY-STRIPS-ACTION-2
 :parameters ()
 :precondition (available ERCC1)
 :effect (and (goal2)))

(:action DUMMY-STRIPS-ACTION-3
 :parameters ()
 :precondition (available Skp2-cdk2p1-cycA)
 :effect (and (goal2)))

(:action DUMMY-STRIPS-ACTION-4
 :parameters ()
 :precondition (available HDAC1-p107-E2F4-DP12-gE2)
 :effect (and (goal3)))

(:action DUMMY-STRIPS-ACTION-5
 :parameters ()
 :precondition (available Raf1-cdc25Ap1)
 :effect (and (goal3)))

(:action DUMMY-STRIPS-ACTION-6
 :parameters ()
 :precondition (available Skp2-Skp1-cdk2p1-cycA)
 :effect (and (goal4)))

(:action DUMMY-STRIPS-ACTION-7
 :parameters ()
 :precondition (available p21-cdk2p1-cycA)
 :effect (and (goal4)))

(:action DUMMY-STRIPS-ACTION-8
 :parameters ()
 :precondition (available SP1-p107-gP)
 :effect (and (goal5)))

(:action DUMMY-STRIPS-ACTION-9
 :parameters ()
 :precondition (available cdc25A)
 :effect (and (goal5)))

(:action DUMMY-STRIPS-ACTION-10
 :parameters ()
 :precondition (available HDAC1-p107-E2F4-DP12)
 :effect (and (goal6)))

(:action DUMMY-STRIPS-ACTION-11
 :parameters ()
 :precondition (available cycE)
 :effect (and (goal6)))

)
