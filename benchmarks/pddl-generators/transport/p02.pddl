; Transport city-sequential-58nodes-1000size-3degree-100mindistance-4trucks-58packages-2seed

(define (problem transport-city-sequential-58nodes-1000size-3degree-100mindistance-4trucks-58packages-2seed)
 (:domain transport)
 (:objects
  city-loc-1 - location
  city-loc-2 - location
  city-loc-3 - location
  city-loc-4 - location
  city-loc-5 - location
  city-loc-6 - location
  city-loc-7 - location
  city-loc-8 - location
  city-loc-9 - location
  city-loc-10 - location
  city-loc-11 - location
  city-loc-12 - location
  city-loc-13 - location
  city-loc-14 - location
  city-loc-15 - location
  city-loc-16 - location
  city-loc-17 - location
  city-loc-18 - location
  city-loc-19 - location
  city-loc-20 - location
  city-loc-21 - location
  city-loc-22 - location
  city-loc-23 - location
  city-loc-24 - location
  city-loc-25 - location
  city-loc-26 - location
  city-loc-27 - location
  city-loc-28 - location
  city-loc-29 - location
  city-loc-30 - location
  city-loc-31 - location
  city-loc-32 - location
  city-loc-33 - location
  city-loc-34 - location
  city-loc-35 - location
  city-loc-36 - location
  city-loc-37 - location
  city-loc-38 - location
  city-loc-39 - location
  city-loc-40 - location
  city-loc-41 - location
  city-loc-42 - location
  city-loc-43 - location
  city-loc-44 - location
  city-loc-45 - location
  city-loc-46 - location
  city-loc-47 - location
  city-loc-48 - location
  city-loc-49 - location
  city-loc-50 - location
  city-loc-51 - location
  city-loc-52 - location
  city-loc-53 - location
  city-loc-54 - location
  city-loc-55 - location
  city-loc-56 - location
  city-loc-57 - location
  city-loc-58 - location
  truck-1 - vehicle
  truck-2 - vehicle
  truck-3 - vehicle
  truck-4 - vehicle
  package-1 - package
  package-2 - package
  package-3 - package
  package-4 - package
  package-5 - package
  package-6 - package
  package-7 - package
  package-8 - package
  package-9 - package
  package-10 - package
  package-11 - package
  package-12 - package
  package-13 - package
  package-14 - package
  package-15 - package
  package-16 - package
  package-17 - package
  package-18 - package
  package-19 - package
  package-20 - package
  package-21 - package
  package-22 - package
  package-23 - package
  package-24 - package
  package-25 - package
  package-26 - package
  package-27 - package
  package-28 - package
  package-29 - package
  package-30 - package
  package-31 - package
  package-32 - package
  package-33 - package
  package-34 - package
  package-35 - package
  package-36 - package
  package-37 - package
  package-38 - package
  package-39 - package
  package-40 - package
  package-41 - package
  package-42 - package
  package-43 - package
  package-44 - package
  package-45 - package
  package-46 - package
  package-47 - package
  package-48 - package
  package-49 - package
  package-50 - package
  package-51 - package
  package-52 - package
  package-53 - package
  package-54 - package
  package-55 - package
  package-56 - package
  package-57 - package
  package-58 - package
  capacity-0 - capacity-number
  capacity-1 - capacity-number
  capacity-2 - capacity-number
  capacity-3 - capacity-number
  capacity-4 - capacity-number
 )
 (:init
  (= (total-cost) 0)
  (capacity-predecessor capacity-0 capacity-1)
  (capacity-predecessor capacity-1 capacity-2)
  (capacity-predecessor capacity-2 capacity-3)
  (capacity-predecessor capacity-3 capacity-4)
  ; 10,289 -> 55,166
  (road city-loc-7 city-loc-3)
  (= (road-length city-loc-7 city-loc-3) 14)
  ; 55,166 -> 10,289
  (road city-loc-3 city-loc-7)
  (= (road-length city-loc-3 city-loc-7) 14)
  ; 570,478 -> 511,390
  (road city-loc-8 city-loc-4)
  (= (road-length city-loc-8 city-loc-4) 11)
  ; 511,390 -> 570,478
  (road city-loc-4 city-loc-8)
  (= (road-length city-loc-4 city-loc-8) 11)
  ; 375,34 -> 301,159
  (road city-loc-10 city-loc-6)
  (= (road-length city-loc-10 city-loc-6) 15)
  ; 301,159 -> 375,34
  (road city-loc-6 city-loc-10)
  (= (road-length city-loc-6 city-loc-10) 15)
  ; 391,577 -> 475,691
  (road city-loc-12 city-loc-5)
  (= (road-length city-loc-12 city-loc-5) 15)
  ; 475,691 -> 391,577
  (road city-loc-5 city-loc-12)
  (= (road-length city-loc-5 city-loc-12) 15)
  ; 315,510 -> 391,577
  (road city-loc-15 city-loc-12)
  (= (road-length city-loc-15 city-loc-12) 11)
  ; 391,577 -> 315,510
  (road city-loc-12 city-loc-15)
  (= (road-length city-loc-12 city-loc-15) 11)
  ; 661,971 -> 550,870
  (road city-loc-18 city-loc-11)
  (= (road-length city-loc-18 city-loc-11) 15)
  ; 550,870 -> 661,971
  (road city-loc-11 city-loc-18)
  (= (road-length city-loc-11 city-loc-18) 15)
  ; 814,319 -> 936,309
  (road city-loc-19 city-loc-16)
  (= (road-length city-loc-19 city-loc-16) 13)
  ; 936,309 -> 814,319
  (road city-loc-16 city-loc-19)
  (= (road-length city-loc-16 city-loc-19) 13)
  ; 648,215 -> 736,138
  (road city-loc-22 city-loc-2)
  (= (road-length city-loc-22 city-loc-2) 12)
  ; 736,138 -> 648,215
  (road city-loc-2 city-loc-22)
  (= (road-length city-loc-2 city-loc-22) 12)
  ; 871,153 -> 736,138
  (road city-loc-23 city-loc-2)
  (= (road-length city-loc-23 city-loc-2) 14)
  ; 736,138 -> 871,153
  (road city-loc-2 city-loc-23)
  (= (road-length city-loc-2 city-loc-23) 14)
  ; 643,91 -> 736,138
  (road city-loc-25 city-loc-2)
  (= (road-length city-loc-25 city-loc-2) 11)
  ; 736,138 -> 643,91
  (road city-loc-2 city-loc-25)
  (= (road-length city-loc-2 city-loc-25) 11)
  ; 643,91 -> 648,215
  (road city-loc-25 city-loc-22)
  (= (road-length city-loc-25 city-loc-22) 13)
  ; 648,215 -> 643,91
  (road city-loc-22 city-loc-25)
  (= (road-length city-loc-22 city-loc-25) 13)
  ; 980,114 -> 990,1
  (road city-loc-27 city-loc-9)
  (= (road-length city-loc-27 city-loc-9) 12)
  ; 990,1 -> 980,114
  (road city-loc-9 city-loc-27)
  (= (road-length city-loc-9 city-loc-27) 12)
  ; 980,114 -> 871,153
  (road city-loc-27 city-loc-23)
  (= (road-length city-loc-27 city-loc-23) 12)
  ; 871,153 -> 980,114
  (road city-loc-23 city-loc-27)
  (= (road-length city-loc-23 city-loc-27) 12)
  ; 162,101 -> 55,166
  (road city-loc-30 city-loc-3)
  (= (road-length city-loc-30 city-loc-3) 13)
  ; 55,166 -> 162,101
  (road city-loc-3 city-loc-30)
  (= (road-length city-loc-3 city-loc-30) 13)
  ; 162,101 -> 301,159
  (road city-loc-30 city-loc-6)
  (= (road-length city-loc-30 city-loc-6) 16)
  ; 301,159 -> 162,101
  (road city-loc-6 city-loc-30)
  (= (road-length city-loc-6 city-loc-30) 16)
  ; 770,694 -> 891,692
  (road city-loc-31 city-loc-14)
  (= (road-length city-loc-31 city-loc-14) 13)
  ; 891,692 -> 770,694
  (road city-loc-14 city-loc-31)
  (= (road-length city-loc-14 city-loc-31) 13)
  ; 770,694 -> 669,658
  (road city-loc-31 city-loc-20)
  (= (road-length city-loc-31 city-loc-20) 11)
  ; 669,658 -> 770,694
  (road city-loc-20 city-loc-31)
  (= (road-length city-loc-20 city-loc-31) 11)
  ; 189,364 -> 311,341
  (road city-loc-32 city-loc-17)
  (= (road-length city-loc-32 city-loc-17) 13)
  ; 311,341 -> 189,364
  (road city-loc-17 city-loc-32)
  (= (road-length city-loc-17 city-loc-32) 13)
  ; 143,814 -> 114,691
  (road city-loc-33 city-loc-28)
  (= (road-length city-loc-33 city-loc-28) 13)
  ; 114,691 -> 143,814
  (road city-loc-28 city-loc-33)
  (= (road-length city-loc-28 city-loc-33) 13)
  ; 138,238 -> 55,166
  (road city-loc-34 city-loc-3)
  (= (road-length city-loc-34 city-loc-3) 11)
  ; 55,166 -> 138,238
  (road city-loc-3 city-loc-34)
  (= (road-length city-loc-3 city-loc-34) 11)
  ; 138,238 -> 10,289
  (road city-loc-34 city-loc-7)
  (= (road-length city-loc-34 city-loc-7) 14)
  ; 10,289 -> 138,238
  (road city-loc-7 city-loc-34)
  (= (road-length city-loc-7 city-loc-34) 14)
  ; 138,238 -> 162,101
  (road city-loc-34 city-loc-30)
  (= (road-length city-loc-34 city-loc-30) 14)
  ; 162,101 -> 138,238
  (road city-loc-30 city-loc-34)
  (= (road-length city-loc-30 city-loc-34) 14)
  ; 138,238 -> 189,364
  (road city-loc-34 city-loc-32)
  (= (road-length city-loc-34 city-loc-32) 14)
  ; 189,364 -> 138,238
  (road city-loc-32 city-loc-34)
  (= (road-length city-loc-32 city-loc-34) 14)
  ; 275,827 -> 238,972
  (road city-loc-35 city-loc-26)
  (= (road-length city-loc-35 city-loc-26) 15)
  ; 238,972 -> 275,827
  (road city-loc-26 city-loc-35)
  (= (road-length city-loc-26 city-loc-35) 15)
  ; 275,827 -> 388,877
  (road city-loc-35 city-loc-29)
  (= (road-length city-loc-35 city-loc-29) 13)
  ; 388,877 -> 275,827
  (road city-loc-29 city-loc-35)
  (= (road-length city-loc-29 city-loc-35) 13)
  ; 275,827 -> 143,814
  (road city-loc-35 city-loc-33)
  (= (road-length city-loc-35 city-loc-33) 14)
  ; 143,814 -> 275,827
  (road city-loc-33 city-loc-35)
  (= (road-length city-loc-33 city-loc-35) 14)
  ; 387,409 -> 511,390
  (road city-loc-36 city-loc-4)
  (= (road-length city-loc-36 city-loc-4) 13)
  ; 511,390 -> 387,409
  (road city-loc-4 city-loc-36)
  (= (road-length city-loc-4 city-loc-36) 13)
  ; 387,409 -> 315,510
  (road city-loc-36 city-loc-15)
  (= (road-length city-loc-36 city-loc-15) 13)
  ; 315,510 -> 387,409
  (road city-loc-15 city-loc-36)
  (= (road-length city-loc-15 city-loc-36) 13)
  ; 387,409 -> 311,341
  (road city-loc-36 city-loc-17)
  (= (road-length city-loc-36 city-loc-17) 11)
  ; 311,341 -> 387,409
  (road city-loc-17 city-loc-36)
  (= (road-length city-loc-17 city-loc-36) 11)
  ; 409,769 -> 475,691
  (road city-loc-37 city-loc-5)
  (= (road-length city-loc-37 city-loc-5) 11)
  ; 475,691 -> 409,769
  (road city-loc-5 city-loc-37)
  (= (road-length city-loc-5 city-loc-37) 11)
  ; 409,769 -> 388,877
  (road city-loc-37 city-loc-29)
  (= (road-length city-loc-37 city-loc-29) 11)
  ; 388,877 -> 409,769
  (road city-loc-29 city-loc-37)
  (= (road-length city-loc-29 city-loc-37) 11)
  ; 409,769 -> 275,827
  (road city-loc-37 city-loc-35)
  (= (road-length city-loc-37 city-loc-35) 15)
  ; 275,827 -> 409,769
  (road city-loc-35 city-loc-37)
  (= (road-length city-loc-35 city-loc-37) 15)
  ; 730,890 -> 853,884
  (road city-loc-38 city-loc-1)
  (= (road-length city-loc-38 city-loc-1) 13)
  ; 853,884 -> 730,890
  (road city-loc-1 city-loc-38)
  (= (road-length city-loc-1 city-loc-38) 13)
  ; 730,890 -> 661,971
  (road city-loc-38 city-loc-18)
  (= (road-length city-loc-38 city-loc-18) 11)
  ; 661,971 -> 730,890
  (road city-loc-18 city-loc-38)
  (= (road-length city-loc-18 city-loc-38) 11)
  ; 647,771 -> 550,870
  (road city-loc-39 city-loc-11)
  (= (road-length city-loc-39 city-loc-11) 14)
  ; 550,870 -> 647,771
  (road city-loc-11 city-loc-39)
  (= (road-length city-loc-11 city-loc-39) 14)
  ; 647,771 -> 669,658
  (road city-loc-39 city-loc-20)
  (= (road-length city-loc-39 city-loc-20) 12)
  ; 669,658 -> 647,771
  (road city-loc-20 city-loc-39)
  (= (road-length city-loc-20 city-loc-39) 12)
  ; 647,771 -> 770,694
  (road city-loc-39 city-loc-31)
  (= (road-length city-loc-39 city-loc-31) 15)
  ; 770,694 -> 647,771
  (road city-loc-31 city-loc-39)
  (= (road-length city-loc-31 city-loc-39) 15)
  ; 647,771 -> 730,890
  (road city-loc-39 city-loc-38)
  (= (road-length city-loc-39 city-loc-38) 15)
  ; 730,890 -> 647,771
  (road city-loc-38 city-loc-39)
  (= (road-length city-loc-38 city-loc-39) 15)
  ; 992,733 -> 891,692
  (road city-loc-40 city-loc-14)
  (= (road-length city-loc-40 city-loc-14) 11)
  ; 891,692 -> 992,733
  (road city-loc-14 city-loc-40)
  (= (road-length city-loc-14 city-loc-40) 11)
  ; 980,922 -> 853,884
  (road city-loc-41 city-loc-1)
  (= (road-length city-loc-41 city-loc-1) 14)
  ; 853,884 -> 980,922
  (road city-loc-1 city-loc-41)
  (= (road-length city-loc-1 city-loc-41) 14)
  ; 488,89 -> 375,34
  (road city-loc-42 city-loc-10)
  (= (road-length city-loc-42 city-loc-10) 13)
  ; 375,34 -> 488,89
  (road city-loc-10 city-loc-42)
  (= (road-length city-loc-10 city-loc-42) 13)
  ; 488,89 -> 453,209
  (road city-loc-42 city-loc-13)
  (= (road-length city-loc-42 city-loc-13) 13)
  ; 453,209 -> 488,89
  (road city-loc-13 city-loc-42)
  (= (road-length city-loc-13 city-loc-42) 13)
  ; 488,89 -> 643,91
  (road city-loc-42 city-loc-25)
  (= (road-length city-loc-42 city-loc-25) 16)
  ; 643,91 -> 488,89
  (road city-loc-25 city-loc-42)
  (= (road-length city-loc-25 city-loc-42) 16)
  ; 130,991 -> 238,972
  (road city-loc-43 city-loc-26)
  (= (road-length city-loc-43 city-loc-26) 11)
  ; 238,972 -> 130,991
  (road city-loc-26 city-loc-43)
  (= (road-length city-loc-26 city-loc-43) 11)
  ; 948,510 -> 817,516
  (road city-loc-44 city-loc-24)
  (= (road-length city-loc-44 city-loc-24) 14)
  ; 817,516 -> 948,510
  (road city-loc-24 city-loc-44)
  (= (road-length city-loc-24 city-loc-44) 14)
  ; 252,724 -> 114,691
  (road city-loc-45 city-loc-28)
  (= (road-length city-loc-45 city-loc-28) 15)
  ; 114,691 -> 252,724
  (road city-loc-28 city-loc-45)
  (= (road-length city-loc-28 city-loc-45) 15)
  ; 252,724 -> 143,814
  (road city-loc-45 city-loc-33)
  (= (road-length city-loc-45 city-loc-33) 15)
  ; 143,814 -> 252,724
  (road city-loc-33 city-loc-45)
  (= (road-length city-loc-33 city-loc-45) 15)
  ; 252,724 -> 275,827
  (road city-loc-45 city-loc-35)
  (= (road-length city-loc-45 city-loc-35) 11)
  ; 275,827 -> 252,724
  (road city-loc-35 city-loc-45)
  (= (road-length city-loc-35 city-loc-45) 11)
  ; 63,882 -> 143,814
  (road city-loc-46 city-loc-33)
  (= (road-length city-loc-46 city-loc-33) 11)
  ; 143,814 -> 63,882
  (road city-loc-33 city-loc-46)
  (= (road-length city-loc-33 city-loc-46) 11)
  ; 63,882 -> 130,991
  (road city-loc-46 city-loc-43)
  (= (road-length city-loc-46 city-loc-43) 13)
  ; 130,991 -> 63,882
  (road city-loc-43 city-loc-46)
  (= (road-length city-loc-43 city-loc-46) 13)
  ; 535,590 -> 475,691
  (road city-loc-47 city-loc-5)
  (= (road-length city-loc-47 city-loc-5) 12)
  ; 475,691 -> 535,590
  (road city-loc-5 city-loc-47)
  (= (road-length city-loc-5 city-loc-47) 12)
  ; 535,590 -> 570,478
  (road city-loc-47 city-loc-8)
  (= (road-length city-loc-47 city-loc-8) 12)
  ; 570,478 -> 535,590
  (road city-loc-8 city-loc-47)
  (= (road-length city-loc-8 city-loc-47) 12)
  ; 535,590 -> 391,577
  (road city-loc-47 city-loc-12)
  (= (road-length city-loc-47 city-loc-12) 15)
  ; 391,577 -> 535,590
  (road city-loc-12 city-loc-47)
  (= (road-length city-loc-12 city-loc-47) 15)
  ; 535,590 -> 669,658
  (road city-loc-47 city-loc-20)
  (= (road-length city-loc-47 city-loc-20) 15)
  ; 669,658 -> 535,590
  (road city-loc-20 city-loc-47)
  (= (road-length city-loc-20 city-loc-47) 15)
  ; 55,401 -> 10,289
  (road city-loc-48 city-loc-7)
  (= (road-length city-loc-48 city-loc-7) 13)
  ; 10,289 -> 55,401
  (road city-loc-7 city-loc-48)
  (= (road-length city-loc-7 city-loc-48) 13)
  ; 55,401 -> 95,520
  (road city-loc-48 city-loc-21)
  (= (road-length city-loc-48 city-loc-21) 13)
  ; 95,520 -> 55,401
  (road city-loc-21 city-loc-48)
  (= (road-length city-loc-21 city-loc-48) 13)
  ; 55,401 -> 189,364
  (road city-loc-48 city-loc-32)
  (= (road-length city-loc-48 city-loc-32) 14)
  ; 189,364 -> 55,401
  (road city-loc-32 city-loc-48)
  (= (road-length city-loc-32 city-loc-48) 14)
  ; 680,507 -> 570,478
  (road city-loc-49 city-loc-8)
  (= (road-length city-loc-49 city-loc-8) 12)
  ; 570,478 -> 680,507
  (road city-loc-8 city-loc-49)
  (= (road-length city-loc-8 city-loc-49) 12)
  ; 680,507 -> 669,658
  (road city-loc-49 city-loc-20)
  (= (road-length city-loc-49 city-loc-20) 16)
  ; 669,658 -> 680,507
  (road city-loc-20 city-loc-49)
  (= (road-length city-loc-20 city-loc-49) 16)
  ; 680,507 -> 817,516
  (road city-loc-49 city-loc-24)
  (= (road-length city-loc-49 city-loc-24) 14)
  ; 817,516 -> 680,507
  (road city-loc-24 city-loc-49)
  (= (road-length city-loc-24 city-loc-49) 14)
  ; 344,994 -> 238,972
  (road city-loc-50 city-loc-26)
  (= (road-length city-loc-50 city-loc-26) 11)
  ; 238,972 -> 344,994
  (road city-loc-26 city-loc-50)
  (= (road-length city-loc-26 city-loc-50) 11)
  ; 344,994 -> 388,877
  (road city-loc-50 city-loc-29)
  (= (road-length city-loc-50 city-loc-29) 13)
  ; 388,877 -> 344,994
  (road city-loc-29 city-loc-50)
  (= (road-length city-loc-29 city-loc-50) 13)
  ; 817,54 -> 736,138
  (road city-loc-51 city-loc-2)
  (= (road-length city-loc-51 city-loc-2) 12)
  ; 736,138 -> 817,54
  (road city-loc-2 city-loc-51)
  (= (road-length city-loc-2 city-loc-51) 12)
  ; 817,54 -> 871,153
  (road city-loc-51 city-loc-23)
  (= (road-length city-loc-51 city-loc-23) 12)
  ; 871,153 -> 817,54
  (road city-loc-23 city-loc-51)
  (= (road-length city-loc-23 city-loc-51) 12)
  ; 641,388 -> 511,390
  (road city-loc-52 city-loc-4)
  (= (road-length city-loc-52 city-loc-4) 13)
  ; 511,390 -> 641,388
  (road city-loc-4 city-loc-52)
  (= (road-length city-loc-4 city-loc-52) 13)
  ; 641,388 -> 570,478
  (road city-loc-52 city-loc-8)
  (= (road-length city-loc-52 city-loc-8) 12)
  ; 570,478 -> 641,388
  (road city-loc-8 city-loc-52)
  (= (road-length city-loc-8 city-loc-52) 12)
  ; 641,388 -> 680,507
  (road city-loc-52 city-loc-49)
  (= (road-length city-loc-52 city-loc-49) 13)
  ; 680,507 -> 641,388
  (road city-loc-49 city-loc-52)
  (= (road-length city-loc-49 city-loc-52) 13)
  ; 980,215 -> 936,309
  (road city-loc-53 city-loc-16)
  (= (road-length city-loc-53 city-loc-16) 11)
  ; 936,309 -> 980,215
  (road city-loc-16 city-loc-53)
  (= (road-length city-loc-16 city-loc-53) 11)
  ; 980,215 -> 871,153
  (road city-loc-53 city-loc-23)
  (= (road-length city-loc-53 city-loc-23) 13)
  ; 871,153 -> 980,215
  (road city-loc-23 city-loc-53)
  (= (road-length city-loc-23 city-loc-53) 13)
  ; 980,215 -> 980,114
  (road city-loc-53 city-loc-27)
  (= (road-length city-loc-53 city-loc-27) 11)
  ; 980,114 -> 980,215
  (road city-loc-27 city-loc-53)
  (= (road-length city-loc-27 city-loc-53) 11)
  ; 31,616 -> 95,520
  (road city-loc-54 city-loc-21)
  (= (road-length city-loc-54 city-loc-21) 12)
  ; 95,520 -> 31,616
  (road city-loc-21 city-loc-54)
  (= (road-length city-loc-21 city-loc-54) 12)
  ; 31,616 -> 114,691
  (road city-loc-54 city-loc-28)
  (= (road-length city-loc-54 city-loc-28) 12)
  ; 114,691 -> 31,616
  (road city-loc-28 city-loc-54)
  (= (road-length city-loc-28 city-loc-54) 12)
  ; 781,978 -> 853,884
  (road city-loc-55 city-loc-1)
  (= (road-length city-loc-55 city-loc-1) 12)
  ; 853,884 -> 781,978
  (road city-loc-1 city-loc-55)
  (= (road-length city-loc-1 city-loc-55) 12)
  ; 781,978 -> 661,971
  (road city-loc-55 city-loc-18)
  (= (road-length city-loc-55 city-loc-18) 12)
  ; 661,971 -> 781,978
  (road city-loc-18 city-loc-55)
  (= (road-length city-loc-18 city-loc-55) 12)
  ; 781,978 -> 730,890
  (road city-loc-55 city-loc-38)
  (= (road-length city-loc-55 city-loc-38) 11)
  ; 730,890 -> 781,978
  (road city-loc-38 city-loc-55)
  (= (road-length city-loc-38 city-loc-55) 11)
  ; 465,993 -> 550,870
  (road city-loc-56 city-loc-11)
  (= (road-length city-loc-56 city-loc-11) 15)
  ; 550,870 -> 465,993
  (road city-loc-11 city-loc-56)
  (= (road-length city-loc-11 city-loc-56) 15)
  ; 465,993 -> 388,877
  (road city-loc-56 city-loc-29)
  (= (road-length city-loc-56 city-loc-29) 14)
  ; 388,877 -> 465,993
  (road city-loc-29 city-loc-56)
  (= (road-length city-loc-29 city-loc-56) 14)
  ; 465,993 -> 344,994
  (road city-loc-56 city-loc-50)
  (= (road-length city-loc-56 city-loc-50) 13)
  ; 344,994 -> 465,993
  (road city-loc-50 city-loc-56)
  (= (road-length city-loc-50 city-loc-56) 13)
  ; 195,594 -> 315,510
  (road city-loc-57 city-loc-15)
  (= (road-length city-loc-57 city-loc-15) 15)
  ; 315,510 -> 195,594
  (road city-loc-15 city-loc-57)
  (= (road-length city-loc-15 city-loc-57) 15)
  ; 195,594 -> 95,520
  (road city-loc-57 city-loc-21)
  (= (road-length city-loc-57 city-loc-21) 13)
  ; 95,520 -> 195,594
  (road city-loc-21 city-loc-57)
  (= (road-length city-loc-21 city-loc-57) 13)
  ; 195,594 -> 114,691
  (road city-loc-57 city-loc-28)
  (= (road-length city-loc-57 city-loc-28) 13)
  ; 114,691 -> 195,594
  (road city-loc-28 city-loc-57)
  (= (road-length city-loc-28 city-loc-57) 13)
  ; 195,594 -> 252,724
  (road city-loc-57 city-loc-45)
  (= (road-length city-loc-57 city-loc-45) 15)
  ; 252,724 -> 195,594
  (road city-loc-45 city-loc-57)
  (= (road-length city-loc-45 city-loc-57) 15)
  ; 546,262 -> 511,390
  (road city-loc-58 city-loc-4)
  (= (road-length city-loc-58 city-loc-4) 14)
  ; 511,390 -> 546,262
  (road city-loc-4 city-loc-58)
  (= (road-length city-loc-4 city-loc-58) 14)
  ; 546,262 -> 453,209
  (road city-loc-58 city-loc-13)
  (= (road-length city-loc-58 city-loc-13) 11)
  ; 453,209 -> 546,262
  (road city-loc-13 city-loc-58)
  (= (road-length city-loc-13 city-loc-58) 11)
  ; 546,262 -> 648,215
  (road city-loc-58 city-loc-22)
  (= (road-length city-loc-58 city-loc-22) 12)
  ; 648,215 -> 546,262
  (road city-loc-22 city-loc-58)
  (= (road-length city-loc-22 city-loc-58) 12)
  (at package-1 city-loc-51)
  (at package-2 city-loc-47)
  (at package-3 city-loc-43)
  (at package-4 city-loc-22)
  (at package-5 city-loc-53)
  (at package-6 city-loc-29)
  (at package-7 city-loc-5)
  (at package-8 city-loc-27)
  (at package-9 city-loc-31)
  (at package-10 city-loc-54)
  (at package-11 city-loc-46)
  (at package-12 city-loc-2)
  (at package-13 city-loc-19)
  (at package-14 city-loc-38)
  (at package-15 city-loc-37)
  (at package-16 city-loc-9)
  (at package-17 city-loc-14)
  (at package-18 city-loc-10)
  (at package-19 city-loc-11)
  (at package-20 city-loc-39)
  (at package-21 city-loc-50)
  (at package-22 city-loc-25)
  (at package-23 city-loc-47)
  (at package-24 city-loc-5)
  (at package-25 city-loc-41)
  (at package-26 city-loc-38)
  (at package-27 city-loc-29)
  (at package-28 city-loc-18)
  (at package-29 city-loc-42)
  (at package-30 city-loc-6)
  (at package-31 city-loc-32)
  (at package-32 city-loc-31)
  (at package-33 city-loc-52)
  (at package-34 city-loc-51)
  (at package-35 city-loc-16)
  (at package-36 city-loc-10)
  (at package-37 city-loc-37)
  (at package-38 city-loc-20)
  (at package-39 city-loc-55)
  (at package-40 city-loc-55)
  (at package-41 city-loc-15)
  (at package-42 city-loc-13)
  (at package-43 city-loc-40)
  (at package-44 city-loc-46)
  (at package-45 city-loc-56)
  (at package-46 city-loc-22)
  (at package-47 city-loc-38)
  (at package-48 city-loc-40)
  (at package-49 city-loc-45)
  (at package-50 city-loc-26)
  (at package-51 city-loc-34)
  (at package-52 city-loc-27)
  (at package-53 city-loc-16)
  (at package-54 city-loc-42)
  (at package-55 city-loc-14)
  (at package-56 city-loc-36)
  (at package-57 city-loc-4)
  (at package-58 city-loc-17)
  (at truck-1 city-loc-16)
  (capacity truck-1 capacity-4)
  (at truck-2 city-loc-40)
  (capacity truck-2 capacity-2)
  (at truck-3 city-loc-26)
  (capacity truck-3 capacity-4)
  (at truck-4 city-loc-8)
  (capacity truck-4 capacity-3)
 )
 (:goal (and
  (at package-1 city-loc-30)
  (at package-2 city-loc-26)
  (at package-3 city-loc-26)
  (at package-4 city-loc-31)
  (at package-5 city-loc-25)
  (at package-6 city-loc-19)
  (at package-7 city-loc-14)
  (at package-8 city-loc-16)
  (at package-9 city-loc-15)
  (at package-10 city-loc-4)
  (at package-11 city-loc-35)
  (at package-12 city-loc-34)
  (at package-13 city-loc-53)
  (at package-14 city-loc-57)
  (at package-15 city-loc-6)
  (at package-16 city-loc-39)
  (at package-17 city-loc-35)
  (at package-18 city-loc-44)
  (at package-19 city-loc-1)
  (at package-20 city-loc-4)
  (at package-21 city-loc-25)
  (at package-22 city-loc-46)
  (at package-23 city-loc-28)
  (at package-24 city-loc-26)
  (at package-25 city-loc-15)
  (at package-26 city-loc-33)
  (at package-27 city-loc-18)
  (at package-28 city-loc-7)
  (at package-29 city-loc-24)
  (at package-30 city-loc-33)
  (at package-31 city-loc-24)
  (at package-32 city-loc-34)
  (at package-33 city-loc-51)
  (at package-34 city-loc-32)
  (at package-35 city-loc-38)
  (at package-36 city-loc-5)
  (at package-37 city-loc-46)
  (at package-38 city-loc-30)
  (at package-39 city-loc-48)
  (at package-40 city-loc-45)
  (at package-41 city-loc-18)
  (at package-42 city-loc-2)
  (at package-43 city-loc-2)
  (at package-44 city-loc-31)
  (at package-45 city-loc-3)
  (at package-46 city-loc-9)
  (at package-47 city-loc-42)
  (at package-48 city-loc-10)
  (at package-49 city-loc-14)
  (at package-50 city-loc-21)
  (at package-51 city-loc-16)
  (at package-52 city-loc-35)
  (at package-53 city-loc-4)
  (at package-54 city-loc-40)
  (at package-55 city-loc-10)
  (at package-56 city-loc-42)
  (at package-57 city-loc-19)
  (at package-58 city-loc-49)
 ))
 (:metric minimize (total-cost))
)
