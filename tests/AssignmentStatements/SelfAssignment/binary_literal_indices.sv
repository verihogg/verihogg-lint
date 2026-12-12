module binary_literal_indices;
  logic [7:0] q;
  int a[2];
  struct packed {logic [3:0] x; logic [3:0] y;} items[2];
  wire [7:0] w;
  initial begin
    q[1'b0] = q[1'b0]; // expect-error at columns 5
    q[1'b1] <= q[1'b1]; // expect-error at columns 5
    q[1'B0] = q[1'B0]; // expect-error at columns 5
    q[1'B1] <= q[1'B1]; // expect-error at columns 5
    a[1'b0] = a[1'b0]; // expect-error at columns 5
    items[1'b1].x = items[1'b1].x; // expect-error at columns 5
    q[1'b1:1'b0] = q[1'b1:1'b0]; // expect-error at columns 5
    q[1'b0 +: 2] = q[1'b0 +: 2]; // expect-error at columns 5
    q[1'b1 -: 2] = q[1'b1 -: 2]; // expect-error at columns 5
    q[0] = q[0]; // expect-error at columns 5
    q[1] = q[1]; // expect-error at columns 5
    a[2'b01] = a[2'b01]; // expect-error at columns 5
    q[8'h01] = q[8'h01]; // expect-error at columns 5
    a[2'sb01] = a[2'sb01]; // expect-error at columns 5
    q[1'b0] = q[1'B0]; // expect-error at columns 5
    q[1'B1] <= q[1'b1]; // expect-error at columns 5
    a[2'b01] = a[2'B01]; // expect-error at columns 5
    items[2'sB01].x = items[2'sb01].x; // expect-error at columns 5
    q[1'B1:1'b0] = q[1'b1:1'B0]; // expect-error at columns 5
    q[1'b0 +: 2] = q[1'B0 +: 2]; // expect-error at columns 5
  end
  assign w[1'b0] = w[1'b0]; // expect-error at columns 10
  assign w[1'B1:1'B0] = w[1'B1:1'B0]; // expect-error at columns 10
  assign w[1'B1] = w[1'b1]; // expect-error at columns 10
endmodule
