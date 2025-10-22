fun main() {
    val humans = listOf(
        Human("Эдуард Кузьмин", 25, 2.5),
        Human("Артур Микаэлян", 28, 2.0)
    )

    val driver = Driver("Яна Семакина", 26, 5.0, "B", "Toyota")

    val totalTime = 5
    for (t in 1..totalTime) {
        println("---------- шаг $t ----------")
        driver.move()
        humans.forEach { it.move() }
        println("-----------------------------\n")
        Thread.sleep(1000)
    }
}
