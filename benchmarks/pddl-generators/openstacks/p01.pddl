(define (problem os)
(:domain openstacks-sequencedstrips-nonADL)
(:objects
n0 n1 n2 n3  - count
)

(:init
(next-count n0 n1) (next-count n1 n2) (next-count n2 n3) 
(stacks-avail n0)

(waiting o1)
(includes o1 p1)

(waiting o2)
(includes o2 p2)

(waiting o3)
(includes o3 p3)

(= (total-cost) 0)
)
(:goal
(and
(shipped o1)
(shipped o2)
(shipped o3)
))
(:metric minimize (total-cost))

)

