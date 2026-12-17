module port_indices_ansi(input int i, j, input var int k,
                         output int o, inout wire [1:0] n);
  int a[4];
  logic [15:0] q;
  struct packed {int x;} items[4];
  initial begin
    a[i] = a[i]; // expect-error at columns 5
    a[j] <= a[j]; // expect-error at columns 5
    a[k] = a[k]; // expect-error at columns 5
    a[o] = a[o]; // expect-error at columns 5
    a[n] = a[n]; // expect-error at columns 5
    q[i +: 4] = q[i +: 4]; // expect-error at columns 5
    items[j].x = items[j].x; // expect-error at columns 5
    a[i] = a[j];
    begin : local_scope
      int i;
      a[i] = a[i]; // expect-error at columns 7
      a[i] = a[port_indices_ansi.i];
    end
  end
endmodule

module port_defaults(input var int i = 1, j = 2);
  int a[4];
  initial begin
    a[i] = a[i]; // expect-error at columns 5
    a[j] = a[j]; // expect-error at columns 5
    a[i] = a[j];
  end
endmodule
