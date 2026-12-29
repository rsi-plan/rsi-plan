(define (domain Pathways-Propositional)
(:requirements :typing)

(:types
    level molecule - object
    simple complex - molecule
)

(:constants
    SP1 pRbp2 Plk1 PCNA p53 HDAC1-p130-E2F4p1-DP12 gP gE2 E2F13p1-DP12 E2F13-DP12p1 E2F13 cdk46p3-cycDp1 cdk46p3-cycD cdk2p1 cdk2 c-Abl APC AP2 - simple

    c-Abl-pRbp1p2 c-Abl-pRbp2 cdk2-cycA-E2F13 cdk2p1-cycA-E2F13 c-Myc-AP2 APCp1 E2F13p1-DP12-gE2 HDAC1-p130-E2F4p1-DP12-gE2 Mdm2-E2F13-DP12p1 Mdm2-E2F13p1-DP12 Mdm2-pRbp1p2 Mdm2-pRbp2 p21-cdk2-cycA p21-cdk2-cycEp1 p21-cdk2-cycE p21-cdk2p1-cycA p21-cdk2p1-cycEp1 p21-cdk2p1-cycE p21-Gadd45 Mdm2 PCNA-cycDp1 PCNA-cycD PCNA-Gadd45 Gadd45 PCNA-p21-cdk2-cycA PCNA-p21-cdk2-cycEp1 cdk2-cycEp1 PCNA-p21-cdk2-cycE cdk2-cycE PCNA-p21-cdk2p1-cycA PCNA-p21-cdk2p1-cycEp1 cdk2p1-cycEp1 PCNA-p21-cdk2p1-cycE cdk2p1-cycE PCNA-p21 p21 pRbp1p2-AP2 pRbp2-AP2 pRbp1p2 c-Fos cdk2-cycA cdk2p1-cycA SP1-E2F13-gP SP1-E2F13 c-Myc cycA cycD cycDp1 cycE cycEp1 p19ARF pol SP1-gP SP1-p107-gP SP1-p107p1-gP SP1-p107p1 p107p1 SP1-p107 p107 - complex)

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
 :precondition (available p21-cdk2-cycA)
 :effect (and (goal1)))

(:action DUMMY-STRIPS-ACTION-1
 :parameters ()
 :precondition (available PCNA-p21-cdk2p1-cycEp1)
 :effect (and (goal1)))

(:action DUMMY-STRIPS-ACTION-2
 :parameters ()
 :precondition (available PCNA-p21-cdk2-cycA)
 :effect (and (goal2)))

(:action DUMMY-STRIPS-ACTION-3
 :parameters ()
 :precondition (available PCNA-p21-cdk2-cycE)
 :effect (and (goal2)))

(:action DUMMY-STRIPS-ACTION-4
 :parameters ()
 :precondition (available PCNA-p21-cdk2p1-cycA)
 :effect (and (goal3)))

(:action DUMMY-STRIPS-ACTION-5
 :parameters ()
 :precondition (available cdk2p1-cycEp1)
 :effect (and (goal3)))

)
