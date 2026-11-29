module port_indices_ansi(input int i, j, input var int k,
                         output int o, inout wire [1:0] n);
  int a[4];
  logic [15:0] q;
  struct packed {int x;} items[4];
  initial begin
    a[i] = a[i]; // self
    a[j] <= a[j]; // self
    a[k] = a[k]; // self
    a[o] = a[o]; // self
    a[n] = a[n]; // self
    q[i +: 4] = q[i +: 4]; // self
    items[j].x = items[j].x; // self
    a[i] = a[j];
    begin : local_scope
      int i;
      a[i] = a[i]; // self
      a[i] = a[port_indices_ansi.i];
    end
  end
endmodule

module port_defaults(input var int i = 1, j = 2);
  int a[4];
  initial begin
    a[i] = a[i]; // self
    a[j] = a[j]; // self
    a[i] = a[j];
  end
endmodule
