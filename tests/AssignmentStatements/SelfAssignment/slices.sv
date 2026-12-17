module slices;
  logic [31:0] q;
  struct packed {logic [15:0] x; logic [15:0] y;} items[2];
  int i, j;
  initial begin
    q[7:0] = q[7:0]; // expect-error at columns 5
    q[7:0] = q[15:8];
    q[(i) +: 4] = q[i +: 4]; // expect-error at columns 5
    q[i -: 4] <= q[i -: 4]; // expect-error at columns 5
    q[i +: 4] = q[i -: 4];
    q[i +: 4] = q[i +: 8];
    items[1].x[7:0] = items[1].x[7:0]; // expect-error at columns 5
    q[i++ +: 4] = q[i++ +: 4];
  end
endmodule
