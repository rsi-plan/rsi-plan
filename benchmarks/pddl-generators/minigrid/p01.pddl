(define (problem grid_room2_fpl_s1_seed1_n0)
  (:domain grid)
  (:objects
    p0 p1 p2 p3
    shape0
    key0
  )
  (:init
    ; Object types
    (place p0) (place p1) (place p2) (place p3)
    (shape shape0)
    (key key0)
    ; Open/locked cells
    (open p0) (open p1) (open p2) (open p3)
    ; Connected cells
    (conn p0 p1)
    (conn p0 p2)
    (conn p1 p0)
    (conn p1 p3)
    (conn p2 p0)
    (conn p2 p3)
    (conn p3 p2)
    (conn p3 p1)
    ; Lock and key shapes
    (key-shape key0 shape0)
    ; Key placement
    (at key0 p0)
    ; Robot placement
    (at-robot p2)
    (arm-empty)
  )
  (:goal (at-robot p0))
)
