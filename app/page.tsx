"use client";

import { useMemo, useState } from "react";

type Resource = {
  title: string;
  description: string;
  category: string;
  tags: string[];
  href: string;
  featured?: boolean;
};

const resources: Resource[] = [
  {
    title: "轨道交通信号",
    description: "车站信号、区间闭塞、联锁系统与铁路信号基础笔记。",
    category: "课程笔记",
    tags: ["专业课", "信号"],
    href: "https://github.com/T3041/learning-hub/tree/main/materials/notes/railway-signal",
    featured: true,
  },
  {
    title: "人工智能基础",
    description: "数学基础、线性回归、支持向量机、神经网络与 CNN 的学习整理。",
    category: "课程笔记",
    tags: ["AI", "机器学习"],
    href: "https://github.com/T3041/learning-hub/tree/main/materials/notes/ai",
    featured: true,
  },
  {
    title: "Python 学习代码",
    description: "从入门练习到小项目，记录编程学习过程中的可复用代码。",
    category: "编程与代码",
    tags: ["Python", "入门"],
    href: "https://github.com/T3041/alien",
    featured: true,
  },
  {
    title: "电子与嵌入式实验",
    description: "模电、数电、微机原理、51 单片机与 Proteus 仿真项目索引。",
    category: "实验项目",
    tags: ["51 单片机", "Proteus"],
    href: "https://github.com/T3041/learning-hub/tree/main/materials/code/traffic-light",
  },
  {
    title: "体感机械臂",
    description: "机械臂控制、通信协议、舵机控制板和项目思路整理。",
    category: "实验项目",
    tags: ["硬件", "项目"],
    href: "https://github.com/T3041/learning-hub/tree/main/materials",
  },
  {
    title: "通信与信号处理",
    description: "通信原理、信号与系统、数字信号处理的复习框架和重点记录。",
    category: "课程笔记",
    tags: ["通信", "DSP"],
    href: "https://github.com/T3041/learning-hub/tree/main/materials/notes/communication",
  },
];

const categories = ["全部", "课程笔记", "编程与代码", "实验项目"];

export default function Home() {
  const [activeCategory, setActiveCategory] = useState("全部");
  const [query, setQuery] = useState("");

  const visibleResources = useMemo(() => {
    const normalizedQuery = query.trim().toLowerCase();
    return resources.filter((resource) => {
      const matchesCategory =
        activeCategory === "全部" || resource.category === activeCategory;
      const searchable = [
        resource.title,
        resource.description,
        resource.category,
        ...resource.tags,
      ]
        .join(" ")
        .toLowerCase();
      return matchesCategory && (!normalizedQuery || searchable.includes(normalizedQuery));
    });
  }, [activeCategory, query]);

  return (
    <main>
      <nav className="topbar" aria-label="主导航">
        <a className="brand" href="#top">
          <span className="brand-mark">T</span>
          <span>T3041 · 学习资料库</span>
        </a>
        <div className="nav-links">
          <a href="#resources">资料导航</a>
          <a href="#projects">项目实践</a>
          <a className="github-link" href="https://github.com/T3041" target="_blank" rel="noreferrer">
            GitHub ↗
          </a>
        </div>
      </nav>

      <section className="hero" id="top">
        <div className="hero-copy">
          <p className="eyebrow">OPEN LEARNING ARCHIVE · 2026</p>
          <h1>把学过的东西，<em>整理成可以复用的知识。</em></h1>
          <p className="hero-text">
            这里记录本科阶段的课程笔记、代码实验与项目实践，重点围绕人工智能、
            通信与信号处理、轨道交通信号和嵌入式开发。
          </p>
          <div className="hero-actions">
            <a className="button primary" href="#resources">浏览资料</a>
            <a className="button secondary" href="https://github.com/T3041" target="_blank" rel="noreferrer">查看 GitHub</a>
          </div>
        </div>
        <div className="hero-card" aria-label="资料库统计">
          <span className="card-label">CURRENT FOCUS</span>
          <strong>从课程笔记到可运行项目</strong>
          <div className="stat-row"><span>课程方向</span><b>06</b></div>
          <div className="stat-row"><span>项目类型</span><b>04</b></div>
          <div className="stat-row"><span>持续更新</span><b>NOW</b></div>
        </div>
      </section>

      <section className="section" id="resources">
        <div className="section-heading">
          <div>
            <p className="eyebrow">CURATED INDEX</p>
            <h2>资料导航</h2>
          </div>
          <p className="section-note">第一版只展示原创笔记、代码与项目入口。</p>
        </div>

        <div className="toolbar">
          <div className="filters" role="tablist" aria-label="资料分类">
            {categories.map((category) => (
              <button
                key={category}
                className={activeCategory === category ? "filter active" : "filter"}
                onClick={() => setActiveCategory(category)}
                role="tab"
                aria-selected={activeCategory === category}
              >
                {category}
              </button>
            ))}
          </div>
          <label className="search-box">
            <span>⌕</span>
            <input
              value={query}
              onChange={(event) => setQuery(event.target.value)}
              placeholder="搜索资料…"
              aria-label="搜索资料"
            />
          </label>
        </div>

        <div className="resource-grid">
          {visibleResources.map((resource) => (
            <article className="resource-card" key={resource.title}>
              <div className="resource-topline">
                <span className="resource-category">{resource.category}</span>
                {resource.featured && <span className="featured">精选</span>}
              </div>
              <h3>{resource.title}</h3>
              <p>{resource.description}</p>
              <div className="tag-row">
                {resource.tags.map((tag) => <span key={tag}>#{tag}</span>)}
              </div>
              <a className="resource-link" href={resource.href} target="_blank" rel="noreferrer">打开入口 <span>↗</span></a>
            </article>
          ))}
        </div>
        {visibleResources.length === 0 && <p className="empty-state">没有找到匹配的资料，换个关键词试试。</p>}
      </section>

      <section className="section projects" id="projects">
        <div className="section-heading">
          <div>
            <p className="eyebrow">BUILD IN PUBLIC</p>
            <h2>项目实践</h2>
          </div>
        </div>
        <div className="project-strip">
          <div><span className="project-number">01</span><strong>交通灯实验</strong><p>从电路设计到单片机程序，记录实验过程与复盘。</p></div>
          <div><span className="project-number">02</span><strong>体感机械臂</strong><p>整理控制代码、通信协议和硬件连接说明。</p></div>
          <div><span className="project-number">03</span><strong>机器学习练习</strong><p>把课程知识转成可以运行、可以解释的小实验。</p></div>
        </div>
      </section>

      <footer className="footer">
        <span>© 2026 T3041 · Learning Archive</span>
        <span>只分享原创整理与可公开内容</span>
      </footer>
    </main>
  );
}
