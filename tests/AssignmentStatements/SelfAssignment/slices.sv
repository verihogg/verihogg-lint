module slices;
  logic [31:0] q;
  logic [0:31] ascending;
  struct packed {logic [15:0] x; logic [15:0] y;} items[2];
  int i, j;
  initial begin
    q[7:0] = q[7:0]; // expect-error at columns 5
    ascending[0:7] <= ascending[0:7]; // expect-error at columns 5
    q[i +: 4] = q[i +: 4]; // expect-error at columns 5
    q[i -: 4] <= q[i -: 4]; // expect-error at columns 5
    q[(i) +: 4] = q[i +: 4]; // expect-error at columns 5
    items[1].x[7:0] = items[1].x[7:0]; // expect-error at columns 5
    q[7:7] = q[7:7]; // expect-error at columns 5
  end
endmodule
