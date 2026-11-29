initial begin
  typedef bit [`WIDTH-1:0] Index;
  int a[Index];
  a = #1 '{1:10, 5:20};
  a = #1 '{1:10, 2:20};
end
