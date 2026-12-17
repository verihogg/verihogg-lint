package imported_index_base;
  typedef bit [3:0] Index;
  localparam int I = 1;
endpackage
package imported_index_alias;
  import imported_index_base::Index;
  typedef Index Alias;
  import imported_index_base::I;
  localparam int J = I + 1;
endpackage
module imported_index_types;
  import imported_index_base::Index;
  localparam int I = 1;
  int a[Index];
  int b[imported_index_alias::Alias];
  typedef enum {COUNT = 4} E;
  int fixed_values[COUNT];
  initial begin
    a = '{1'd1 + 1'd1: 10, 2: 20}; // expect-error at columns 28
    a = '{1'd1 + 1'd1: 10, 0: 20};
    b = '{imported_index_alias::J: 10, 2: 20}; // expect-error at columns 40
    b = '{imported_index_alias::J: 10, 1: 20};
    fixed_values = '{I: 10, 1: 20, default: 0}; // expect-error at columns 29
    fixed_values = '{I: 10, 2: 20, default: 0};
  end
endmodule
