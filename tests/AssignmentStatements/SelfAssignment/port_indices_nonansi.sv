module port_indices_nonansi(i, j, k, l, o, n);
  input [1:0] i, j;
  input var int k, l;
  output o;
  integer o;
  inout wire [1:0] n;
  int a[4];
  initial begin
    a[i] = a[i]; // expect-error at columns 5
    a[j] <= a[j]; // expect-error at columns 5
    a[k] = a[k]; // expect-error at columns 5
    a[l] = a[l]; // expect-error at columns 5
    a[o] = a[o]; // expect-error at columns 5
    a[n] = a[n]; // expect-error at columns 5
    a[i] = a[j];
    begin : local_scope
      int k;
      a[k] = a[k]; // expect-error at columns 7
      a[k] = a[port_indices_nonansi.k];
    end
  end
endmodule
