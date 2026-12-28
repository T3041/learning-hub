import type { NextConfig } from "next";

const nextConfig: NextConfig = {
  output: "export",
  trailingSlash: true,
  basePath: "/learning-hub",
  assetPrefix: "/learning-hub/",
};

export default nextConfig;
