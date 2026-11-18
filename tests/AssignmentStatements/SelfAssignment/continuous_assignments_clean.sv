module continuous_assignments_clean(input wire [1:0] i, j);
  localparam int I = 1, J = 2;
  wire [15:0] q, r;
  wire a[4];
  logic [3:0] value;
  typedef struct packed {logic [7:0] x; logic [7:0] y;} pair_t;
  wire pair_t item;
  function int next_index(); return 1; endfunction
  assign q = r;
  assign q[7:0] = q[15:8];
  assign q[I +: 4] = q[J +: 4];
  assign q[I +: 4] = q[I -: 4];
  assign a[I] = a[J];
  assign a[I] = a[next_index()];
  assign item.x = item.y;
  assign item.x[3:0] = item.x[7:4];
  assign q = (q & r);
  assign #1 r = r;
  assign (strong1, weak0) r = r;
  initial begin
    value = #1 value;
    value <= #1 value;
    assign value = value;
    deassign value;
    force q = q;
    release q;
  end
endmodule
