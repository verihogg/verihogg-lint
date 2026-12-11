module constant_values;
  localparam int INDEX = 1;
  localparam int FIRST = INDEX;
  localparam int SECOND = 1;
  int values[2];
  initial begin
    values = '{INDEX: 10, 1: 20, default: 0}; // expect-error at columns 27
    values = '{FIRST: 10, SECOND: 20, default: 0}; // expect-error at columns 27
  end
endmodule
