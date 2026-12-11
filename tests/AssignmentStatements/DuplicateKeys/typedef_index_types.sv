package duplicate_index_types;
  typedef bit signed [1:0] signed_index;
endpackage

module typedef_index_types;
  typedef bit [1:0] unsigned_index;
  typedef unsigned_index index_alias;
  typedef index_alias chained_index;
  typedef bit signed [1:0] signed_index;
  int builtin[bit [1:0]];
  int single[unsigned_index];
  int chain[chained_index];
  int signed_values[signed_index];
  int package_values[duplicate_index_types::signed_index];
  localparam int SIZE = 8;
  int fixed_values[SIZE];
  initial begin
    builtin = '{1: 10, 5: 20}; // expect-error at columns 24
    single = '{1: 10, 5: 20, default: 0}; // expect-error at columns 23
    single = '{1: 10, 6: 20};
    chain = '{5: 10, 1: 20}; // expect-error at columns 22
    chain = '{1: 10, 6: 20};
    signed_values = '{-1: 10, 3: 20}; // expect-error at columns 31
    signed_values = '{-1: 10, 2: 20};
    package_values = '{-1: 10, 3: 20}; // expect-error at columns 32
    package_values = '{-1: 10, 2: 20};
    fixed_values = '{1: 10, 5: 20, default: 0};
  end
endmodule
