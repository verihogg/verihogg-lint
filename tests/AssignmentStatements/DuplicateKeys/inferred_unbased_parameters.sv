package inferred_unbased_package;
  parameter Ones = '1;
endpackage

module inferred_unbased_header #(localparam Header = '1);
  int a[bit [31:0]];
  initial begin
    a = '{inferred_unbased_package::Ones:10, 32'hffffffff:20}; // expect-error at columns 46
    a = '{Header:10, 32'hffffffff:20}; // expect-error at columns 22
    a = '{Header:10, 1:20};
  end
endmodule
