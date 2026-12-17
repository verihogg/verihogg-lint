module constant_indices #(parameter int P = 1, Q = 2);
  localparam int I = 1, H = 7;
  typedef enum int {FIRST = 0, SECOND = 1} index_t;
  int a[4];
  logic [15:0] q;
  initial begin
    a[P] = a[P]; // expect-error at columns 5
    a[P] = a[Q];
    a[I] = a[I]; // expect-error at columns 5
    a[FIRST] = a[FIRST]; // expect-error at columns 5
    a[FIRST] = a[SECOND];
    q[H:0] = q[H:0]; // expect-error at columns 5
    q[H:0] = q[H:1];
  end
endmodule
