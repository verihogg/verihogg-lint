module constant_dependencies #(parameter int OVERRIDE = 1);
  localparam int INDEX = 1;
  localparam int INDIRECT = INDEX;
  localparam int SAME_INDEX = 1;
  localparam int DEPENDENT = OVERRIDE;
  localparam int INDIRECT_DEPENDENT = DEPENDENT;
  int values[2];
  initial begin
    values = '{INDIRECT: 10, 1: 20, default: 0}; // expect-error at columns 30
    values = '{INDIRECT: 10, SAME_INDEX: 20, default: 0}; // expect-error at columns 30
    values = '{INDIRECT_DEPENDENT: 10, 1: 20, default: 0};
  end
endmodule
