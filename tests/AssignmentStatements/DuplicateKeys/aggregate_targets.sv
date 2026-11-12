package target_rows;
  typedef int Row[4];
  typedef Row Rows[2];
endpackage

module aggregate_targets;
  localparam int I = 1;
  typedef int Row[4];
  typedef Row Alias;
  typedef Alias Rows[2];
  Row a, b;
  var Alias c;
  Alias initialized = '{I: 10, 1: 20, default: 0};
  Rows matrix;
  Row selected[2];
  target_rows::Rows qualified;
  typedef int Indexed[bit [3:0]];
  typedef Indexed IndexedRows[2];
  Indexed indexed[2];
  IndexedRows indexed_matrix;
  initial begin
    a = '{I: 10, 1: 20, default: 0};
    b = '{I: 10, 2: 20, default: 0};
    c = '{I + 1: 10, 2: 20, default: 0};
    c = '{I + 1: 10, 1: 20, default: 0};
    matrix = '{0: '{I: 10, 1: 20, default: 0}, default: '{default: 0}};
    selected[0] = '{I: 10, 1: 20, default: 0};
    selected[1] <= '{I: 10, 2: 20, default: 0};
    qualified = '{0: '{I: 10, 1: 20, default: 0}, default: '{default: 0}};
    indexed[0] = '{1'd1 + 1'd1: 10, 2: 20};
    indexed[1] = '{1'd1 + 1'd1: 10, 0: 20};
    indexed_matrix = '{0: '{1'd1 + 1'd1: 10, 2: 20}, default: '{default: 0}};
    indexed_matrix = '{0: '{1'd1 + 1'd1: 10, 0: 20}, default: '{default: 0}};
  end
  initial begin : inner
    typedef int Row[8];
    Row local_values;
    localparam int I = 2;
    local_values = '{I: 10, 2: 20, default: 0};
    local_values = '{I: 10, 1: 20, default: 0};
  end
endmodule
