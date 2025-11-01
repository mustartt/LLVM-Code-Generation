define i32 @foo(i32 noundef %arg) {
bb:
  %i = shl i32 5, 3
  %i1 = icmp ne i32 %arg, 0
  br i1 %i1, label %bb2, label %bb4

bb2:                                              ; preds = %bb
  %i3 = sdiv i32 %i, 5
  br label %bb6

bb4:                                              ; preds = %bb
  %i5 = or i32 %i, 3855
  br label %bb6

bb6:                                              ; preds = %bb4, %bb2
  %.0 = phi i32 [ %i3, %bb2 ], [ %i5, %bb4 ]
  ret i32 %.0
}

