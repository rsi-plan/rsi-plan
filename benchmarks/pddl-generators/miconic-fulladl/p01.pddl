


(define (problem mixed-f3-p2-u20-v5-d5-a60-n10-A20-B80-N50-F5)
   (:domain miconic)
   (:objects p0 p1 - passenger
             f0 f1 f2 - floor)


(:init
(above f0 f1)
(above f0 f2)

(above f1 f2)



(origin p0 f1)
(destin p0 f0)

(origin p1 f1)
(destin p1 f2)






(lift-at f0)
)


(:goal (forall (?p - passenger) (served ?p)))
)


