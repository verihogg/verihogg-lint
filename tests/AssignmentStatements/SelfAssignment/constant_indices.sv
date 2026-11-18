module constant_indices #(parameter int P = 1, parameter Q = 2);
  localparam [3:0] I = 1;
  localparam signed H = 7;
  typedef enum int {FIRST = 0, SECOND = 1} index_t;
  enum {LOW = 0, HIGH = 3} bounds;
  int a[4];
  logic [15:0] q;
  struct packed {int x; int y;} items[4];
  initial begin
    a[P] = a[P];
    a[Q] <= a[(Q)];
    a[I] = a[I];
    a[FIRST] = a[FIRST];
    q[H:0] = q[H:0];
    q[HIGH:LOW] <= q[HIGH:LOW];
    q[I +: 4] = q[I +: 4];
    items[SECOND].x = items[SECOND].x;
    begin : local_constants
      localparam int I = 2;
      enum {FIRST = 2} local_index;
      a[I] = a[I];
      a[FIRST] = a[FIRST];
    end
  end
endmodule
