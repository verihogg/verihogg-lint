module constant_indices #(parameter int P = 1, parameter Q = 2);
  localparam [3:0] I = 1;
  localparam signed H = 7;
  typedef enum int {FIRST = 0, SECOND = 1} index_t;
  enum {LOW = 0, HIGH = 3} bounds;
  int a[4];
  logic [15:0] q;
  struct packed {int x; int y;} items[4];
  initial begin
    a[P] = a[P]; // expect-error at columns 5
    a[Q] <= a[(Q)]; // expect-error at columns 5
    a[I] = a[I]; // expect-error at columns 5
    a[FIRST] = a[FIRST]; // expect-error at columns 5
    q[H:0] = q[H:0]; // expect-error at columns 5
    q[HIGH:LOW] <= q[HIGH:LOW]; // expect-error at columns 5
    q[I +: 4] = q[I +: 4]; // expect-error at columns 5
    items[SECOND].x = items[SECOND].x; // expect-error at columns 5
    begin : local_constants
      localparam int I = 2;
      enum {FIRST = 2} local_index;
      a[I] = a[I]; // expect-error at columns 7
      a[FIRST] = a[FIRST]; // expect-error at columns 7
    end
  end
endmodule
