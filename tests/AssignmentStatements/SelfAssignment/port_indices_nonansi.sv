module port_indices_nonansi(i, j, k, l, o, n);
  input [1:0] i, j;
  input var int k, l;
  output o;
  integer o;
  inout wire [1:0] n;
  int a[4];
  initial begin
    a[i] = a[i]; // self
    a[j] <= a[j]; // self
    a[k] = a[k]; // self
    a[l] = a[l]; // self
    a[o] = a[o]; // self
    a[n] = a[n]; // self
    a[i] = a[j];
    begin : local_scope
      int k;
      a[k] = a[k]; // self
      a[k] = a[port_indices_nonansi.k];
    end
  end
endmodule
