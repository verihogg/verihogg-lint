module continuous_assignments(input wire [1:0] i);
  localparam int I = 1, H = 7;
  typedef enum int {FIRST = 0, SECOND = 1} index_t;
  wire [15:0] q, r;
  wire a[4], matrix[2][2];
  int storage[4];
  wire [1:0] index;
  logic [3:0] value;
  typedef struct packed {logic [7:0] x; logic [7:0] y;} pair_t;
  wire pair_t item;
  assign value = value; // expect-error at columns 10
  assign q = q; // expect-error at columns 10
  assign q[7:0] = q[7:0]; // expect-error at columns 10
  assign q[I +: 4] = q[I +: 4]; // expect-error at columns 10
  assign q[H -: 4] = q[H -: 4]; // expect-error at columns 10
  assign a[I] = a[I]; // expect-error at columns 10
  assign a[FIRST] = a[FIRST]; // expect-error at columns 10
  initial storage[i] = storage[i]; // expect-error at columns 11
  initial storage[index] = storage[index]; // expect-error at columns 11
  assign matrix[0][1] = matrix[0][1]; // expect-error at columns 10
  assign item.x = item.x; // expect-error at columns 10
  assign item.x[3:0] = item.x[3:0]; // expect-error at columns 10
  assign q = q, r = r; // expect-error at columns 10, 17
endmodule
