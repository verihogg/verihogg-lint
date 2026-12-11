localparam UnitOnes = '1;

package inferred_unbased_package;
  parameter Ones = '1;
  localparam Copy = Ones;
  localparam signed Signed = ('1);
  typedef bit [Ones[5]:0] Index;
endpackage

module inferred_unbased_package_use #();
  parameter Body = '1;
  parameter unsigned Unsigned = '1;
  int a[bit [31:0]];
  int indexed[inferred_unbased_package::Index];
  initial begin
    a = '{UnitOnes:10, 32'hffffffff:20}; // expect-error at columns 24
    a = '{UnitOnes:10, 1:20};
    a = '{inferred_unbased_package::Ones:10, 32'hffffffff:20}; // expect-error at columns 46
    a = '{inferred_unbased_package::Ones:10, 1:20};
    a = '{inferred_unbased_package::Copy:10, 32'hffffffff:20}; // expect-error at columns 46
    a = '{inferred_unbased_package::Copy:10, 1:20};
    a = '{inferred_unbased_package::Signed[5]:10, 1:20}; // expect-error at columns 51
    a = '{inferred_unbased_package::Signed[5]:10, 0:20};
    a = '{Body:10, 32'hffffffff:20}; // expect-error at columns 20
    a = '{Body:10, 1:20};
    a = '{Unsigned:10, 32'hffffffff:20}; // expect-error at columns 24
    a = '{Unsigned:10, 1:20};
    indexed = '{1:10, 5:20}; // expect-error at columns 23
    indexed = '{1:10, 3:20};
  end
endmodule

module inferred_unbased_header #(
  localparam Header = '1, Copy = Header,
  localparam signed SignedHeader = '1
);
  int a[bit [31:0]];
  initial begin
    a = '{Header:10, 32'hffffffff:20}; // expect-error at columns 22
    a = '{Header:10, 1:20};
    a = '{Copy:10, 32'hffffffff:20}; // expect-error at columns 20
    a = '{Copy:10, 1:20};
    a = '{SignedHeader[5]:10, 1:20}; // expect-error at columns 31
    a = '{SignedHeader[5]:10, 0:20};
  end
endmodule
