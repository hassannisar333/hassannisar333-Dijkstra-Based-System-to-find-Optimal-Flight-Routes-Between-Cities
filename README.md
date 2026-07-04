# Dijkstra-Based System for Optimal Flight Routes Between Cities

## Overview

The Dijkstra-Based System for Optimal Flight Routes Between Cities is a C++ application that finds the shortest and most efficient flight path between cities using Dijkstra's Algorithm. The project represents cities as nodes and flight routes as weighted edges in a graph and calculates the minimum-cost path between a source and destination.

## Features

* Add and manage cities and flight routes
* Find the shortest path between two cities
* Display the total distance or cost of the route
* Graph-based representation of the flight network
* Efficient path computation using Dijkstra's Algorithm
* User-friendly console interface

## Technologies Used

* Programming Language: C++
* Concepts: Data Structures and Algorithms (DSA), Graph Theory, Problem Solving
* Development Environment: Visual Studio Code / Dev-C++

## Data Structures and Algorithms Used

* Graph (Adjacency List)
* Priority Queue (Min Heap)
* Vectors
* Dijkstra's Shortest Path Algorithm

## How It Works

1. The user enters the available cities and flight connections.
2. Each flight route is represented as an edge with a weight (distance or cost).
3. The user selects a source city and a destination city.
4. The system applies Dijkstra's Algorithm to compute the shortest route.
5. The application displays the optimal path and its total cost or distance.

## Example

Flight Routes:

* Islamabad → Lahore (270 km)
* Islamabad → Peshawar (180 km)
* Peshawar → Lahore (380 km)

Source: Islamabad
Destination: Lahore

Output:

* Shortest Path: Islamabad → Lahore
* Total Distance: 270 km

## Project Structure

* Graph Creation Module
* Route Management System
* Dijkstra Algorithm Implementation
* User Interface Module
* Path Display System

## Learning Outcomes

Through this project, I gained practical experience in:

* Implementing graph-based algorithms.
* Using adjacency lists and priority queues.
* Solving shortest-path problems efficiently.
* Applying data structures to real-world scenarios.
* Improving problem-solving and algorithmic thinking skills.

## Time Complexity

Using a priority queue and adjacency list:

```text
O((V + E) log V)
```

Where:

* V = Number of vertices (cities)
* E = Number of edges (flight routes)

## Future Improvements

* Add a graphical user interface (GUI).
* Store flight data in a database using SQL.
* Support multiple transportation methods.
* Display routes on an interactive map.
* Add real-time flight information and route updates.


