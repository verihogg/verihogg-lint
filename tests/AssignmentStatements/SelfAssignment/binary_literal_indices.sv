module binary_literal_indices;
  logic [7:0] q;
  int a[2];
  wire [7:0] w;
  initial begin
    q[1'b0] = q[1'B0]; // expect-error at columns 5: b and B denote the same base
    q[1'B1] <= q[1'b1]; // expect-error at columns 5
    q[1'b0] = q[1'B1];
    a[2'b01] = a[2'B01]; // expect-error at columns 5
    a[2'sb01] = a[2'B01];
    q[1'B1:1'b0] = q[1'b1:1'B0]; // expect-error at columns 5
  end
  assign w[1'B1] = w[1'b1]; // expect-error at columns 10
endmodule
