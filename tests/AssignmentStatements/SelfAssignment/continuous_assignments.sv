module continuous_assignments;
  wire [15:0] q, r;
  logic [3:0] value;
  localparam int I = 1;
  assign q = q, r = r; // expect-error at columns 10, 17
  assign q[I +: 4] = q[I +: 4]; // expect-error at columns 10
  assign q[7:0] = q[15:8];
  assign #1 r = r;
  assign (strong1, weak0) r = r;
  initial begin
    value = #1 value;
    value <= #1 value;
    assign value = value;
    deassign value;
  end
endmodule
