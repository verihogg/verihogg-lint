package duplicate_index_pkg;
  localparam int INDEX = 1;
endpackage

module qualified_keys;
  localparam int INDEX = 2;
  int values[4];
  initial begin
    values = '{duplicate_index_pkg::INDEX: 10, 1: 20, default: 0}; // expect-error at columns 48
    values = '{duplicate_index_pkg::INDEX + INDEX: 10, 3: 20, default: 0}; // expect-error at columns 56
    values = '{duplicate_index_pkg::INDEX: 10, INDEX: 20, default: 0};
  end
endmodule
